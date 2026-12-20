#ifndef SLCAN_H
#define SLCAN_H

#include <stddef.h>
#include <stdint.h>

#include "can_port.h"

/* The PC protocol: SLCAN text lines ending in '\r', with CANable 2.0's CAN FD letters, plus "M2"
 * for loopback. python-can and SavvyCAN speak it, so changing it breaks them. */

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
    SLCAN_FRAME,
} slcan_command_type_t;

typedef struct {
    slcan_command_type_t type;
    uint32_t bitrate;  /* SLCAN_SET_BITRATE and SLCAN_SET_DATA_BITRATE */
    can_mode_t mode;   /* SLCAN_SET_MODE */
    can_frame_t frame; /* SLCAN_FRAME */
} slcan_command_t;

/* Reads one line, given without its '\r'. */
void slcan_parse(const char *line, size_t length, slcan_command_t *command);

/* Writes a valid frame as a line, '\r' included, and returns its length. `line` must hold
 * SLCAN_LINE_MAX_BYTES. */
size_t slcan_format_frame(const can_frame_t *frame, char *line);

#endif
