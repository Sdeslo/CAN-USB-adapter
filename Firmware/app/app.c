#include "app.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "can_port.h"
#include "clock_port.h"
#include "host_port.h"
#include "slcan.h"
#include "status_led.h"
#include "termination_port.h"
#include "update_port.h"

#define INPUT_CHUNK_BYTES (64U)
#define SEND_TIMEOUT_MS (100U)
#define VERSION_REPLY "V0100\r"
#define ERROR_REPLY "\a"

static can_config_t config;
static bool is_open;
static can_mode_t open_mode;
static bool has_timestamps;
static can_error_t latest_error;

static uint8_t input[INPUT_CHUNK_BYTES];
static size_t input_length;
static size_t input_index;

static char line[SLCAN_LINE_MAX_BYTES];
static size_t line_length;
static bool line_is_too_long;

static can_frame_t to_can;
static bool has_to_can;
static uint32_t to_can_since_ms;
static bool can_is_stuck;

static char output[HOST_PORT_WRITE_MAX_BYTES];
static size_t output_length;

static void reply(const char *text) {
    const size_t length = strlen(text);
    if (length <= (sizeof output - output_length)) {
        (void)memcpy(&output[output_length], text, length);
        output_length += length;
    }
}

static void reply_error(void) {
    reply(ERROR_REPLY);
    status_led_error(clock_port_now_ms());
}

static void open_channel(can_mode_t mode) {
    if (is_open) {
        /* python-can opens twice. */
        if (mode != open_mode) {
            reply_error();
        }
        return;
    }
    can_config_t wanted = config;
    wanted.mode = mode;
    if (!can_port_start(&wanted)) {
        reply_error();
        return;
    }
    is_open = true;
    open_mode = mode;
    can_is_stuck = false;

    can_status_t left_over;
    can_port_status(&left_over);
    latest_error = CAN_ERROR_NONE;
}

static void reply_status(void) {
    can_status_t status;
    can_port_status(&status);
    if (status.error == CAN_ERROR_NONE) {
        status.error = latest_error;
    }
    latest_error = CAN_ERROR_NONE;

    char text[SLCAN_STATUS_BYTES];
    slcan_format_status(&status, can_port_lost_count(), text);
    reply(text);
}

static void close_channel(void) {
    can_port_stop();
    is_open = false;
    has_to_can = false;
    has_timestamps = false;
    config.mode = CAN_MODE_NORMAL;
}

static bool send_pending_frame(void) {
    if (!has_to_can) {
        return true;
    }
    if (can_port_send(&to_can)) {
        status_led_frame(clock_port_now_ms());
        can_is_stuck = false;
    } else if (can_is_stuck || ((clock_port_now_ms() - to_can_since_ms) >= SEND_TIMEOUT_MS)) {
        can_is_stuck = true;
        reply_error();
    } else {
        return false;
    }
    has_to_can = false;
    return true;
}

static void run_command(const slcan_command_t *command) {
    switch (command->type) {
    case SLCAN_EMPTY:
        break;
    case SLCAN_SET_BITRATE:
        if (is_open) {
            reply_error();
        } else {
            config.bitrate = command->bitrate;
        }
        break;
    case SLCAN_SET_DATA_BITRATE:
        if (is_open) {
            reply_error();
        } else {
            config.data_bitrate = command->bitrate;
        }
        break;
    case SLCAN_SET_MODE:
        if (is_open) {
            reply_error();
        } else {
            config.mode = command->mode;
        }
        break;
    case SLCAN_SET_TIMESTAMPS:
        if (is_open) {
            reply_error();
        } else {
            has_timestamps = command->timestamps_enabled;
        }
        break;
    case SLCAN_OPEN:
        open_channel(config.mode);
        break;
    case SLCAN_OPEN_LISTEN_ONLY:
        open_channel(CAN_MODE_LISTEN_ONLY);
        break;
    case SLCAN_CLOSE:
        close_channel();
        break;
    case SLCAN_VERSION:
        reply(VERSION_REPLY);
        break;
    case SLCAN_SET_TERMINATION:
        termination_port_set(command->termination_enabled);
        break;
    case SLCAN_ENTER_UPDATE_MODE:
        if (is_open) {
            reply_error();
        } else {
            update_port_restart();
        }
        break;
    case SLCAN_FRAME:
        if (!is_open || (open_mode == CAN_MODE_LISTEN_ONLY)) {
            reply_error();
        } else {
            to_can = command->frame;
            has_to_can = true;
            to_can_since_ms = clock_port_now_ms();
        }
        break;
    case SLCAN_STATUS:
        if (!is_open) {
            reply_error();
        } else {
            reply_status();
        }
        break;
    case SLCAN_INVALID:
    default:
        reply_error();
        break;
    }
}

static void end_line(void) {
    if (line_is_too_long) {
        reply_error();
    } else {
        slcan_command_t command;
        slcan_parse(line, line_length, &command);
        run_command(&command);
    }
    line_length = 0U;
    line_is_too_long = false;
}

static void handle_input(void) {
    if (!send_pending_frame()) {
        return;
    }
    if (input_index == input_length) {
        input_length = host_port_read(input, sizeof input);
        input_index = 0U;
    }
    while (input_index < input_length) {
        const char c = (char)input[input_index];
        input_index++;
        if (c == '\r') {
            end_line();
            if (!send_pending_frame()) {
                return;
            }
        } else if (c == '\n') {
        } else if (line_length < sizeof line) {
            line[line_length] = c;
            line_length++;
        } else {
            line_is_too_long = true;
        }
    }
}

static void handle_output(void) {
    can_frame_t frame;
    while (((sizeof output - output_length) >= SLCAN_LINE_MAX_BYTES) && can_port_receive(&frame)) {
        output_length += slcan_format_frame(&frame, has_timestamps, &output[output_length]);
        status_led_frame(clock_port_now_ms());
    }
    if ((output_length > 0U) && host_port_write((const uint8_t *)output, output_length)) {
        output_length = 0U;
    }
}

static void close_channel_if_the_port_closed(void) {
    if (!host_port_was_closed()) {
        return;
    }
    close_channel();
    line_length = 0U;
    line_is_too_long = false;
    input_index = input_length;
    output_length = 0U;
}

static void watch_bus(void) {
    if (!is_open) {
        return;
    }
    can_status_t status;
    can_port_status(&status);
    if (status.error != CAN_ERROR_NONE) {
        latest_error = status.error;
    }
    if (can_port_rejoin_if_bus_off()) {
        status_led_error(clock_port_now_ms());
    }
}

void app_init(void) {
    config = (can_config_t){.bitrate = 500000U, .data_bitrate = 2000000U, .mode = CAN_MODE_NORMAL};
    is_open = false;
    has_timestamps = false;
    input_length = 0U;
    input_index = 0U;
    line_length = 0U;
    line_is_too_long = false;
    has_to_can = false;
    can_is_stuck = false;
    output_length = 0U;
    status_led_init();
    termination_port_set(false);
}

void app_step(void) {
    close_channel_if_the_port_closed();
    watch_bus();
    handle_input();
    handle_output();
    status_led_update(is_open, clock_port_now_ms());
}
