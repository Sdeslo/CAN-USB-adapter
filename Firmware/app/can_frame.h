#ifndef CAN_FRAME_H
#define CAN_FRAME_H

#include <stdbool.h>
#include <stdint.h>

#include "can_port.h"

/* CAN's rules for frames, independent of the controller. */

/* True if the id, length and flags can go on the bus. */
bool can_frame_is_valid(const can_frame_t *frame);

/* The 4-bit length code on the bus. `length` must be a valid CAN length. */
uint8_t can_frame_dlc_from_length(uint8_t length);

/* Data bytes for a length code. Classic CAN never carries more than 8. */
uint8_t can_frame_length_from_dlc(uint8_t dlc, bool is_fd);

#endif
