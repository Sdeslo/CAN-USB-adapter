#ifndef TERMINATION_PORT_H
#define TERMINATION_PORT_H

#include <stdbool.h>

/* The adapter's own 120 ohm resistor across CAN_H and CAN_L. */
void termination_port_set(bool is_enabled);

#endif
