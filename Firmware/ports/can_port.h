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

/* The values of the two enums are the digits of the "E" reply in slcan.h. */
typedef enum {
    CAN_STATE_OK,
    CAN_STATE_WARNING,
    CAN_STATE_PASSIVE,
    CAN_STATE_BUS_OFF,
} can_state_t;

typedef enum {
    CAN_ERROR_NONE,
    CAN_ERROR_STUFF,
    CAN_ERROR_FORM,
    CAN_ERROR_NO_ACK,
    CAN_ERROR_SENT_RECESSIVE_READ_DOMINANT,
    CAN_ERROR_SENT_DOMINANT_READ_RECESSIVE,
    CAN_ERROR_CRC,
} can_error_t;

typedef struct {
    can_state_t state;
    can_error_t error;
    uint8_t tx_errors;
    uint8_t rx_errors;
} can_status_t;

bool can_port_start(const can_config_t *config);

void can_port_stop(void);

bool can_port_send(const can_frame_t *frame);

bool can_port_receive(can_frame_t *frame);

bool can_port_rejoin_if_bus_off(void);

/* `error` is the latest one since the previous call, so call often. Only while started. */
void can_port_status(can_status_t *status);

uint32_t can_port_lost_count(void);

#endif
