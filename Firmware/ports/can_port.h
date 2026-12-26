#ifndef CAN_PORT_H
#define CAN_PORT_H

#include <stdbool.h>
#include <stdint.h>

/* The CAN bus. No function blocks. */

#define CAN_FRAME_MAX_DATA_BYTES (64U)

typedef struct {
    uint32_t id; /* 11 bits, or 29 if is_extended */
    bool is_extended;
    bool is_remote; /* classic CAN only */
    bool is_fd;
    bool has_bit_rate_switch; /* FD only */
    uint8_t length;           /* data bytes: 0 to 8, or for FD also 12, 16, 20, 24, 32, 48, 64 */
    uint8_t data[CAN_FRAME_MAX_DATA_BYTES];
    uint32_t received_ms; /* received frames only: clock_port_now_ms() on arrival */
} can_frame_t;

typedef enum {
    CAN_MODE_NORMAL,
    /* Receives without ever driving the bus, not even to acknowledge. */
    CAN_MODE_LISTEN_ONLY,
    /* The adapter receives its own frames and nothing reaches the bus. */
    CAN_MODE_INTERNAL_LOOPBACK,
} can_mode_t;

typedef struct {
    uint32_t bitrate;      /* bit/s */
    uint32_t data_bitrate; /* bit/s for the data part of FD frames: 2 or 5 million */
    can_mode_t mode;
} can_config_t;

/* Joins the bus. False if the controller can't do these settings. */
bool can_port_start(const can_config_t *config);

/* Leaves the bus and discards the frames not yet sent or collected. */
void can_port_stop(void);

/* Queues one frame for sending. False if there is no room yet, or the frame is not valid. */
bool can_port_send(const can_frame_t *frame);

/* Takes the oldest received frame. False if none is waiting. */
bool can_port_receive(can_frame_t *frame);

/* Received frames dropped since start because they were not collected in time. */
uint32_t can_port_lost_count(void);

#endif
