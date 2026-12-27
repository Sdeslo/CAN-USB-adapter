#include "slcan.h"

#include <stdbool.h>
#include <string.h>

#include "can_frame.h"

#define STANDARD_ID_DIGITS (3U)
#define EXTENDED_ID_DIGITS (8U)
#define CLASSIC_MAX_DLC (8U)
#define TIMESTAMP_DIGITS (4U)
#define TIMESTAMP_PERIOD_MS (60000U)
#define LOST_COUNT_DIGITS (4U)
#define LOST_COUNT_MAX (0xFFFFU)

/* "S0" to "S9". S7 is 750 kbit/s, which an 80 MHz CAN clock cannot produce. */
static const uint32_t NOMINAL_BITRATES[] = {10000U,  20000U,  50000U, 100000U,  125000U,
                                            250000U, 500000U, 0U,     1000000U, 83333U};

static int hex_value(char c) {
    if ((c >= '0') && (c <= '9')) {
        return c - '0';
    }
    if ((c >= 'A') && (c <= 'F')) {
        return c - 'A' + 10;
    }
    if ((c >= 'a') && (c <= 'f')) {
        return c - 'a' + 10;
    }
    return -1;
}

static bool read_hex(const char *text, size_t digits, uint32_t *value) {
    *value = 0U;
    for (size_t i = 0U; i < digits; i++) {
        const int digit = hex_value(text[i]);
        if (digit < 0) {
            return false;
        }
        *value = (*value << 4U) | (uint32_t)digit;
    }
    return true;
}

static bool parse_frame(const char *line, size_t length, can_frame_t *frame) {
    const char letter = line[0];
    const bool is_extended = (letter >= 'A') && (letter <= 'Z');
    const char kind = is_extended ? (char)(letter - 'A' + 'a') : letter;
    const size_t id_digits = is_extended ? EXTENDED_ID_DIGITS : STANDARD_ID_DIGITS;
    const size_t data_start = 1U + id_digits + 1U;

    *frame = (can_frame_t){
        .is_extended = is_extended,
        .is_remote = kind == 'r',
        .is_fd = (kind == 'd') || (kind == 'b'),
        .has_bit_rate_switch = kind == 'b',
    };

    uint32_t dlc = 0U;
    if ((length < data_start) || !read_hex(&line[1], id_digits, &frame->id) ||
        !read_hex(&line[1U + id_digits], 1U, &dlc) || (!frame->is_fd && (dlc > CLASSIC_MAX_DLC))) {
        return false;
    }
    frame->length = can_frame_length_from_dlc((uint8_t)dlc, frame->is_fd);

    const size_t data_bytes = frame->is_remote ? 0U : frame->length;
    if (length != (data_start + (2U * data_bytes))) {
        return false;
    }
    for (size_t i = 0U; i < data_bytes; i++) {
        uint32_t byte = 0U;
        if (!read_hex(&line[data_start + (2U * i)], 2U, &byte)) {
            return false;
        }
        frame->data[i] = (uint8_t)byte;
    }
    return can_frame_is_valid(frame);
}

static int argument(const char *line, size_t length) {
    if ((length != 2U) || (line[1] < '0') || (line[1] > '9')) {
        return -1;
    }
    return line[1] - '0';
}

void slcan_parse(const char *line, size_t length, slcan_command_t *command) {
    *command = (slcan_command_t){.type = SLCAN_INVALID};
    if (length == 0U) {
        command->type = SLCAN_EMPTY;
        return;
    }

    if ((length == 4U) && (memcmp(line, "boot", 4U) == 0)) {
        command->type = SLCAN_ENTER_UPDATE_MODE;
        return;
    }

    if ((length == 5U) && (memcmp(line, "term", 4U) == 0) &&
        ((line[4] == '0') || (line[4] == '1'))) {
        command->type = SLCAN_SET_TERMINATION;
        command->termination_enabled = line[4] == '1';
        return;
    }

    const int value = argument(line, length);
    switch (line[0]) {
    case 'S':
        if ((value >= 0) && (NOMINAL_BITRATES[value] != 0U)) {
            command->type = SLCAN_SET_BITRATE;
            command->bitrate = NOMINAL_BITRATES[value];
        }
        break;
    case 'Y':
        if ((value == 2) || (value == 5)) {
            command->type = SLCAN_SET_DATA_BITRATE;
            command->bitrate = (uint32_t)value * 1000000U;
        }
        break;
    case 'M':
        if ((value >= 0) && (value <= 2)) {
            command->type = SLCAN_SET_MODE;
            command->mode = (value == 0)   ? CAN_MODE_NORMAL
                            : (value == 1) ? CAN_MODE_LISTEN_ONLY
                                           : CAN_MODE_INTERNAL_LOOPBACK;
        }
        break;
    case 'Z':
        if ((value == 0) || (value == 1)) {
            command->type = SLCAN_SET_TIMESTAMPS;
            command->timestamps_enabled = value == 1;
        }
        break;
    case 'O':
        command->type = (length == 1U) ? SLCAN_OPEN : SLCAN_INVALID;
        break;
    case 'L':
        command->type = (length == 1U) ? SLCAN_OPEN_LISTEN_ONLY : SLCAN_INVALID;
        break;
    case 'C':
        command->type = (length == 1U) ? SLCAN_CLOSE : SLCAN_INVALID;
        break;
    case 'V':
        command->type = (length == 1U) ? SLCAN_VERSION : SLCAN_INVALID;
        break;
    case 'E':
        command->type = (length == 1U) ? SLCAN_STATUS : SLCAN_INVALID;
        break;
    case 't':
    case 'T':
    case 'r':
    case 'R':
    case 'd':
    case 'D':
    case 'b':
    case 'B':
        if (parse_frame(line, length, &command->frame)) {
            command->type = SLCAN_FRAME;
        }
        break;
    default:
        break;
    }
}

static size_t write_hex(char *text, uint32_t value, size_t digits) {
    static const char HEX[] = "0123456789ABCDEF";
    for (size_t i = 0U; i < digits; i++) {
        const uint32_t shift = 4U * (uint32_t)(digits - 1U - i);
        text[i] = HEX[(value >> shift) & 0xFU];
    }
    return digits;
}

void slcan_format_status(const can_status_t *status, uint32_t lost_count, char *text) {
    size_t length = 0U;
    text[length++] = 'E';
    length += write_hex(&text[length], (uint32_t)status->state, 1U);
    length += write_hex(&text[length], (uint32_t)status->error, 1U);
    length += write_hex(&text[length], status->tx_errors, 2U);
    length += write_hex(&text[length], status->rx_errors, 2U);
    length += write_hex(&text[length], (lost_count > LOST_COUNT_MAX) ? LOST_COUNT_MAX : lost_count,
                        LOST_COUNT_DIGITS);
    text[length++] = '\r';
    text[length] = '\0';
}

size_t slcan_format_frame(const can_frame_t *frame, bool with_timestamp, char *line) {
    char letter = 't';
    if (frame->is_remote) {
        letter = 'r';
    } else if (frame->is_fd) {
        letter = frame->has_bit_rate_switch ? 'b' : 'd';
    }
    if (frame->is_extended) {
        letter = (char)(letter - 'a' + 'A');
    }

    size_t length = 0U;
    line[length++] = letter;
    length += write_hex(&line[length], frame->id,
                        frame->is_extended ? EXTENDED_ID_DIGITS : STANDARD_ID_DIGITS);
    length += write_hex(&line[length], can_frame_dlc_from_length(frame->length), 1U);
    if (!frame->is_remote) {
        for (size_t i = 0U; i < frame->length; i++) {
            length += write_hex(&line[length], frame->data[i], 2U);
        }
    }
    if (with_timestamp) {
        length +=
            write_hex(&line[length], frame->received_ms % TIMESTAMP_PERIOD_MS, TIMESTAMP_DIGITS);
    }
    line[length++] = '\r';
    return length;
}
