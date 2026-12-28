#include "usb_cdc_adapter.h"

#include <string.h>

#include "byte_ring.h"
#include "host_port.h"
#include "stm32g4xx_hal.h"
#include "usbd_cdc_if.h"

#define RX_QUEUE_CAPACITY_BYTES (1024U)
#define USB_SOF_FREQUENCY_HZ (1000U)
#define LINE_STATE_DTR (0x0001U)

_Static_assert(RX_QUEUE_CAPACITY_BYTES >= CDC_DATA_FS_OUT_PACKET_SIZE,
               "the receive queue must hold at least one USB packet");

extern USBD_HandleTypeDef hUsbDeviceFS;

static uint8_t rx_storage[RX_QUEUE_CAPACITY_BYTES];
static byte_ring_t rx_queue = {.storage = rx_storage, .capacity = RX_QUEUE_CAPACITY_BYTES};
static bool rx_paused;
static bool is_dtr_set;
static bool was_closed;

/* The USB stack reads this while sending, so it must outlive host_port_write(). */
static uint8_t tx_buffer[HOST_PORT_WRITE_MAX_BYTES];

/* Reception is armed only when a whole packet fits. Otherwise the PC waits and nothing is lost. */
static void arm_reception_if_room(void) {
    rx_paused = byte_ring_free(&rx_queue) < CDC_DATA_FS_OUT_PACKET_SIZE;
    if (!rx_paused) {
        (void)USBD_CDC_ReceivePacket(&hUsbDeviceFS);
    }
}

void usb_cdc_adapter_start_clock_sync(void) {
    __HAL_RCC_CRS_CLK_ENABLE();

    const RCC_CRSInitTypeDef crs = {
        .Prescaler = RCC_CRS_SYNC_DIV1,
        .Source = RCC_CRS_SYNC_SOURCE_USB,
        .Polarity = RCC_CRS_SYNC_POLARITY_RISING,
        .ReloadValue = __HAL_RCC_CRS_RELOADVALUE_CALCULATE(HSI48_VALUE, USB_SOF_FREQUENCY_HZ),
        .ErrorLimitValue = RCC_CRS_ERRORLIMIT_DEFAULT,
        .HSI48CalibrationValue = RCC_CRS_HSI48CALIBRATION_DEFAULT,
    };
    HAL_RCCEx_CRSConfig(&crs);
}

void usb_cdc_adapter_on_init(void) {
    byte_ring_init(&rx_queue, rx_storage, sizeof rx_storage);
    rx_paused = false;
}

void usb_cdc_adapter_on_receive(const uint8_t *data, uint32_t length) {
    (void)byte_ring_push(&rx_queue, data, length);
    arm_reception_if_room();
}

void usb_cdc_adapter_on_line_state(uint16_t line_state) {
    const bool is_set = (line_state & LINE_STATE_DTR) != 0U;
    if (is_dtr_set && !is_set) {
        was_closed = true;
    }
    is_dtr_set = is_set;
}

bool host_port_was_closed(void) {
    const uint32_t primask = __get_PRIMASK();
    __disable_irq();

    const bool result = was_closed;
    was_closed = false;

    __set_PRIMASK(primask);
    return result;
}

size_t host_port_read(uint8_t *buffer, size_t capacity) {
    const uint32_t primask = __get_PRIMASK();
    __disable_irq();

    const size_t length = byte_ring_pop(&rx_queue, buffer, capacity);
    if (rx_paused) {
        arm_reception_if_room();
    }

    __set_PRIMASK(primask);
    return length;
}

bool host_port_write(const uint8_t *data, size_t length) {
    if (length > sizeof tx_buffer) {
        return false;
    }
    if (length == 0U) {
        return true;
    }

    bool accepted = false;
    const uint32_t primask = __get_PRIMASK();
    __disable_irq();

    const USBD_CDC_HandleTypeDef *cdc = hUsbDeviceFS.pClassData;
    if ((hUsbDeviceFS.dev_state == USBD_STATE_CONFIGURED) && (cdc != NULL) &&
        (cdc->TxState == 0U)) {
        (void)memcpy(tx_buffer, data, length);
        accepted = CDC_Transmit_FS(tx_buffer, (uint16_t)length) == (uint8_t)USBD_OK;
    }

    __set_PRIMASK(primask);
    return accepted;
}
