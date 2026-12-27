#ifndef CAN_FRAME_H
#define CAN_FRAME_H

#include <stdbool.h>
#include <stdint.h>

#include "can_port.h"

bool can_frame_is_valid(const can_frame_t *frame);

/* `length` must be a valid CAN length. */
uint8_t can_frame_dlc_from_length(uint8_t length);

uint8_t can_frame_length_from_dlc(uint8_t dlc, bool is_fd);

#endif
