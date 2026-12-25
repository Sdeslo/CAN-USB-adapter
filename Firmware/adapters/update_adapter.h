#ifndef UPDATE_ADAPTER_H
#define UPDATE_ADAPTER_H

/* What the generated code calls. update_port.h is what the app calls. */

/* Enters the bootloader if update_port_restart() asked for it before the last reset.
 * Call first thing in main(), while every peripheral is still in its reset state. */
void update_adapter_jump_if_requested(void);

#endif
