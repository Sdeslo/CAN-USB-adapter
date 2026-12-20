#include "can_frame.h"

#include <stddef.h>

#define STANDARD_ID_MAX (0x7FFU)
#define EXTENDED_ID_MAX (0x1FFFFFFFU)
#define CLASSIC_MAX_DATA_BYTES (8U)
#define DLC_COUNT (16U)

static const uint8_t LENGTH_FOR_DLC[DLC_COUNT] = {0U, 1U,  2U,  3U,  4U,  5U,  6U,  7U,
                                                  8U, 12U, 16U, 20U, 24U, 32U, 48U, 64U};

static bool is_fd_length(uint8_t length) {
    for (size_t dlc = 0U; dlc < DLC_COUNT; dlc++) {
        if (LENGTH_FOR_DLC[dlc] == length) {
            return true;
        }
    }
    return false;
}

bool can_frame_is_valid(const can_frame_t *frame) {
    const uint32_t id_max = frame->is_extended ? EXTENDED_ID_MAX : STANDARD_ID_MAX;
    if (frame->id > id_max) {
        return false;
    }
    if (frame->is_fd) {
        return !frame->is_remote && is_fd_length(frame->length);
    }
    return !frame->has_bit_rate_switch && (frame->length <= CLASSIC_MAX_DATA_BYTES);
}

uint8_t can_frame_dlc_from_length(uint8_t length) {
    uint8_t dlc = 0U;
    while ((dlc < (DLC_COUNT - 1U)) && (LENGTH_FOR_DLC[dlc] < length)) {
        dlc++;
    }
    return dlc;
}

uint8_t can_frame_length_from_dlc(uint8_t dlc, bool is_fd) {
    const uint8_t length = (dlc < DLC_COUNT) ? LENGTH_FOR_DLC[dlc] : LENGTH_FOR_DLC[DLC_COUNT - 1U];
    if (!is_fd && (length > CLASSIC_MAX_DATA_BYTES)) {
        return CLASSIC_MAX_DATA_BYTES;
    }
    return length;
}
