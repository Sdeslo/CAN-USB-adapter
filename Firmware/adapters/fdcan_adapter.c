#include "byte_ring.h"
#include "can_frame.h"
#include "can_port.h"
#include "clock_port.h"
#include "fdcan.h"

#define RX_QUEUE_FRAMES (32U)
#define RX_HARDWARE_FIFO_FRAMES (3U)

static uint8_t rx_storage[RX_QUEUE_FRAMES * sizeof(can_frame_t)];
static byte_ring_t rx_queue = {.storage = rx_storage, .capacity = sizeof rx_storage};
static volatile uint32_t lost_count;

typedef struct {
    uint32_t quanta;
    uint32_t segment_1;
    uint32_t segment_2;
} bit_shape_t;

static const bit_shape_t NOMINAL_SHAPE = {.quanta = 16U, .segment_1 = 13U, .segment_2 = 2U};
static const bit_shape_t DATA_2M_SHAPE = {.quanta = 20U, .segment_1 = 15U, .segment_2 = 4U};
static const bit_shape_t DATA_5M_SHAPE = {.quanta = 16U, .segment_1 = 12U, .segment_2 = 3U};

#define NOMINAL_PRESCALER_MAX (512U)
#define DATA_PRESCALER_MAX (32U)

static uint32_t prescaler_for(uint32_t bitrate, uint32_t quanta, uint32_t maximum) {
    if (bitrate == 0U) {
        return 0U;
    }
    const uint32_t clock_hz = HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_FDCAN);
    const uint32_t quanta_per_second = bitrate * quanta;
    const uint32_t prescaler = (clock_hz + (quanta_per_second / 2U)) / quanta_per_second;
    if ((prescaler == 0U) || (prescaler > maximum)) {
        return 0U;
    }
    const uint32_t actual = clock_hz / (prescaler * quanta);
    const uint32_t error = (actual > bitrate) ? (actual - bitrate) : (bitrate - actual);
    return (error <= (bitrate / 1000U)) ? prescaler : 0U;
}

static uint32_t hal_mode(can_mode_t mode) {
    switch (mode) {
    case CAN_MODE_NORMAL:
        return FDCAN_MODE_NORMAL;
    case CAN_MODE_INTERNAL_LOOPBACK:
        return FDCAN_MODE_INTERNAL_LOOPBACK;
    case CAN_MODE_LISTEN_ONLY:
    default:
        return FDCAN_MODE_BUS_MONITORING;
    }
}

void can_port_stop(void) {
    (void)HAL_FDCAN_Stop(&hfdcan2);

    const uint32_t primask = __get_PRIMASK();
    __disable_irq();
    byte_ring_init(&rx_queue, rx_storage, sizeof rx_storage);
    __set_PRIMASK(primask);
}

bool can_port_start(const can_config_t *config) {
    can_port_stop();
    lost_count = 0U;

    const bit_shape_t *data = (config->data_bitrate == 5000000U) ? &DATA_5M_SHAPE : &DATA_2M_SHAPE;
    const uint32_t nominal_prescaler =
        prescaler_for(config->bitrate, NOMINAL_SHAPE.quanta, NOMINAL_PRESCALER_MAX);
    const uint32_t data_prescaler =
        prescaler_for(config->data_bitrate, data->quanta, DATA_PRESCALER_MAX);
    if ((nominal_prescaler == 0U) || (data_prescaler == 0U)) {
        return false;
    }

    /* This replaces the values CubeMX set: the PC chooses the bit rates. */
    hfdcan2.Init.Mode = hal_mode(config->mode);
    hfdcan2.Init.NominalPrescaler = nominal_prescaler;
    hfdcan2.Init.NominalTimeSeg1 = NOMINAL_SHAPE.segment_1;
    hfdcan2.Init.NominalTimeSeg2 = NOMINAL_SHAPE.segment_2;
    hfdcan2.Init.NominalSyncJumpWidth = NOMINAL_SHAPE.segment_2;
    hfdcan2.Init.DataPrescaler = data_prescaler;
    hfdcan2.Init.DataTimeSeg1 = data->segment_1;
    hfdcan2.Init.DataTimeSeg2 = data->segment_2;
    hfdcan2.Init.DataSyncJumpWidth = data->segment_2;
    if (HAL_FDCAN_Init(&hfdcan2) != HAL_OK) {
        return false;
    }

    /* At these data rates the transceiver delays the bits too much to check them without
     * compensation. The offset is the data sample point, in FDCAN clock periods. */
    const uint32_t delay_offset = hfdcan2.Init.DataPrescaler * hfdcan2.Init.DataTimeSeg1;
    if ((HAL_FDCAN_ConfigTxDelayCompensation(&hfdcan2, delay_offset, 0U) != HAL_OK) ||
        (HAL_FDCAN_EnableTxDelayCompensation(&hfdcan2) != HAL_OK)) {
        return false;
    }

    if (HAL_FDCAN_ActivateNotification(
            &hfdcan2, FDCAN_IT_RX_FIFO0_NEW_MESSAGE | FDCAN_IT_RX_FIFO0_MESSAGE_LOST, 0U) !=
        HAL_OK) {
        return false;
    }
    return HAL_FDCAN_Start(&hfdcan2) == HAL_OK;
}

bool can_port_send(const can_frame_t *frame) {
    if (!can_frame_is_valid(frame) || (HAL_FDCAN_GetTxFifoFreeLevel(&hfdcan2) == 0U)) {
        return false;
    }

    const FDCAN_TxHeaderTypeDef header = {
        .Identifier = frame->id,
        .IdType = frame->is_extended ? FDCAN_EXTENDED_ID : FDCAN_STANDARD_ID,
        .TxFrameType = frame->is_remote ? FDCAN_REMOTE_FRAME : FDCAN_DATA_FRAME,
        .DataLength = can_frame_dlc_from_length(frame->length),
        .ErrorStateIndicator = FDCAN_ESI_ACTIVE,
        .BitRateSwitch = frame->has_bit_rate_switch ? FDCAN_BRS_ON : FDCAN_BRS_OFF,
        .FDFormat = frame->is_fd ? FDCAN_FD_CAN : FDCAN_CLASSIC_CAN,
        .TxEventFifoControl = FDCAN_NO_TX_EVENTS,
        .MessageMarker = 0U,
    };
    return HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan2, &header, frame->data) == HAL_OK;
}

bool can_port_receive(can_frame_t *frame) {
    const uint32_t primask = __get_PRIMASK();
    __disable_irq();

    const size_t length = byte_ring_pop(&rx_queue, (uint8_t *)frame, sizeof *frame);

    __set_PRIMASK(primask);
    return length == sizeof *frame;
}

bool can_port_rejoin_if_bus_off(void) {
    /* BO stays set while the controller waits to rejoin, so INIT is what tells whether it was
     * already asked. */
    if (((hfdcan2.Instance->CCCR & FDCAN_CCCR_INIT) == 0U) ||
        ((hfdcan2.Instance->PSR & FDCAN_PSR_BO) == 0U)) {
        return false;
    }
    CLEAR_BIT(hfdcan2.Instance->CCCR, FDCAN_CCCR_INIT);
    return true;
}

static can_error_t error_from_code(uint32_t code) {
    /* 0 is "no error" and 7 "nothing new since the last read". */
    return ((code >= (uint32_t)CAN_ERROR_STUFF) && (code <= (uint32_t)CAN_ERROR_CRC))
               ? (can_error_t)code
               : CAN_ERROR_NONE;
}

void can_port_status(can_status_t *status) {
    /* Read once: reading PSR resets its error codes. */
    const uint32_t psr = hfdcan2.Instance->PSR;
    const uint32_t ecr = hfdcan2.Instance->ECR;

    status->state = CAN_STATE_OK;
    if ((psr & FDCAN_PSR_BO) != 0U) {
        status->state = CAN_STATE_BUS_OFF;
    } else if ((psr & FDCAN_PSR_EP) != 0U) {
        status->state = CAN_STATE_PASSIVE;
    } else if ((psr & FDCAN_PSR_EW) != 0U) {
        status->state = CAN_STATE_WARNING;
    }

    /* Errors in the fast part of an FD frame have their own field. */
    status->error = error_from_code((psr & FDCAN_PSR_LEC) >> FDCAN_PSR_LEC_Pos);
    if (status->error == CAN_ERROR_NONE) {
        status->error = error_from_code((psr & FDCAN_PSR_DLEC) >> FDCAN_PSR_DLEC_Pos);
    }

    status->tx_errors = (uint8_t)((ecr & FDCAN_ECR_TEC) >> FDCAN_ECR_TEC_Pos);
    status->rx_errors = (uint8_t)((ecr & FDCAN_ECR_REC) >> FDCAN_ECR_REC_Pos);
}

uint32_t can_port_lost_count(void) {
    return lost_count;
}

void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs) {
    if ((RxFifo0ITs & FDCAN_IT_RX_FIFO0_MESSAGE_LOST) != 0U) {
        lost_count++;
    }

    for (uint32_t i = 0U; (i < RX_HARDWARE_FIFO_FRAMES) &&
                          (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) > 0U);
         i++) {
        FDCAN_RxHeaderTypeDef header;
        can_frame_t frame = {0};
        if (HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &header, frame.data) != HAL_OK) {
            break;
        }

        frame.id = header.Identifier;
        frame.is_extended = header.IdType == FDCAN_EXTENDED_ID;
        frame.is_remote = header.RxFrameType == FDCAN_REMOTE_FRAME;
        frame.is_fd = header.FDFormat == FDCAN_FD_CAN;
        frame.has_bit_rate_switch = header.BitRateSwitch == FDCAN_BRS_ON;
        frame.length = can_frame_length_from_dlc((uint8_t)header.DataLength, frame.is_fd);
        frame.received_ms = clock_port_now_ms();

        if (!byte_ring_push(&rx_queue, (const uint8_t *)&frame, sizeof frame)) {
            lost_count++;
        }
    }
}
