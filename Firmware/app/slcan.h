#ifndef SLCAN_H
#define SLCAN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "can_port.h"

/* The PC protocol: SLCAN text lines ending in '\r', with CANable 2.0's CAN FD letters, plus "M2"
 * for loopback. python-can and SavvyCAN speak it, so changing it breaks them.
 *
 * Our own additions:
 *
 * "term1" and "term0" switch the 120 ohm termination on and off. It starts off, can be changed at
 * any time, and stays as set until the adapter loses power.
 *
 * "boot" restarts the board into its USB bootloader, to flash new firmware.
 * Like the settings, it is refused while the channel is open. */

/* Longest line: 'B', 8 id digits, the length code and 64 data bytes, plus the '\r'. */
#define SLCAN_LINE_MAX_BYTES (139U)

typedef enum {
    SLCAN_INVALID,
    SLCAN_EMPTY, /* python-can sends a bare '\r' */
    SLCAN_SET_BITRATE,
    SLCAN_SET_DATA_BITRATE,
    SLCAN_SET_MODE,
    SLCAN_OPEN,
    SLCAN_OPEN_LISTEN_ONLY,
    SLCAN_CLOSE,
    SLCAN_VERSION,
    SLCAN_ENTER_UPDATE_MODE,
    SLCAN_SET_TERMINATION,
    SLCAN_FRAME,
} slcan_command_type_t;

typedef struct {
    slcan_command_type_t type;
    uint32_t bitrate;         /* SLCAN_SET_BITRATE and SLCAN_SET_DATA_BITRATE */
    can_mode_t mode;          /* SLCAN_SET_MODE */
    can_frame_t frame;        /* SLCAN_FRAME */
    bool termination_enabled; /* SLCAN_SET_TERMINATION */
} slcan_command_t;

/* Reads one line, given without its '\r'. */
void slcan_parse(const char *line, size_t length, slcan_command_t *command);

/* Writes a valid frame as a line, '\r' included, and returns its length. `line` must hold
 * SLCAN_LINE_MAX_BYTES. */
size_t slcan_format_frame(const can_frame_t *frame, char *line);

#endif
