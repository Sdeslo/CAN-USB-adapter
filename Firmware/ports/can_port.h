#ifndef CAN_PORT_H
#define CAN_PORT_H

#include <stdbool.h>
#include <stdint.h>

#define CAN_FRAME_MAX_DATA_BYTES (64U)

typedef struct {
    uint32_t id;
    bool is_extended;
    bool is_remote;
    bool is_fd;
    bool has_bit_rate_switch;
    uint8_t length;
    uint8_t data[CAN_FRAME_MAX_DATA_BYTES];
    uint32_t received_ms;
} can_frame_t;

typedef enum {
    CAN_MODE_NORMAL,
    CAN_MODE_LISTEN_ONLY,
    CAN_MODE_INTERNAL_LOOPBACK,
} can_mode_t;

typedef struct {
    uint32_t bitrate;
    uint32_t data_bitrate;
    can_mode_t mode;
} can_config_t;

bool can_port_start(const can_config_t *config);

void can_port_stop(void);

bool can_port_send(const can_frame_t *frame);

bool can_port_receive(can_frame_t *frame);

bool can_port_rejoin_if_bus_off(void);

uint32_t can_port_lost_count(void);

#endif
