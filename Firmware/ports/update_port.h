#ifndef UPDATE_PORT_H
#define UPDATE_PORT_H

/* Restarts the board into the chip's built-in USB bootloader, to flash new firmware.
 * Does not return. */
void update_port_restart(void);

#endif
