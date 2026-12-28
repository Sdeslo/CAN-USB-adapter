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
 * The channel also closes, as on "C", when the PC closes the port. The sign is DTR dropping, so a
 * program that never raises DTR leaves the channel open.
 *
 * "term1" and "term0" switch the 120 ohm termination on and off. It starts off, can be changed at
 * any time, and stays as set until the adapter loses power.
 *
 * "Z1" and "Z0" turn timestamps on and off, as in Lawicel's SLCAN: each received frame then ends
 * in 4 hex digits, the millisecond it arrived, from 0 to 59999 and around again. They are off
 * again after a close, and can't be changed while the channel is open.
 *
 * "boot" restarts the board into its USB bootloader, to flash new firmware.
 * Like the settings, it is refused while the channel is open.
 *
 * "E" asks how the bus is doing, and is refused while the channel is closed. The reply is
 * "Esettrrllll":
 *   s     state: 0 OK, 1 warning, 2 error passive, 3 bus-off
 *   e     latest error since the previous "E": 0 none, 1 stuff, 2 form, 3 no acknowledge,
 *         4 sent recessive but read dominant, 5 sent dominant but read recessive, 6 CRC
 *   tt    transmit error count, in hex
 *   rr    receive error count, in hex
 *   llll  received frames lost since the channel opened, in hex, at most FFFF */

/* Longest line: 'B', 8 id digits, the length code, 64 data bytes, the timestamp and the '\r'. */
#define SLCAN_LINE_MAX_BYTES (143U)
#define SLCAN_STATUS_BYTES (13U)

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
    SLCAN_SET_TIMESTAMPS,
    SLCAN_FRAME,
    SLCAN_STATUS,
} slcan_command_type_t;

typedef struct {
    slcan_command_type_t type;
    uint32_t bitrate;
    can_mode_t mode;
    can_frame_t frame;
    bool termination_enabled;
    bool timestamps_enabled;
} slcan_command_t;

void slcan_parse(const char *line, size_t length, slcan_command_t *command);

/* `line` must hold SLCAN_LINE_MAX_BYTES. */
size_t slcan_format_frame(const can_frame_t *frame, bool with_timestamp, char *line);

/* `text` must hold SLCAN_STATUS_BYTES, and ends with '\0'. */
void slcan_format_status(const can_status_t *status, uint32_t lost_count, char *text);

#endif
