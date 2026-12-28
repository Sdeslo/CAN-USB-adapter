#ifndef WATCHDOG_ADAPTER_H
#define WATCHDOG_ADAPTER_H

/* Resets the board if the main loop stops refreshing it for about a second. Only a reset stops it
 * again, so start it after update_adapter_on_start(), or it runs on into the ROM bootloader. */
void watchdog_adapter_start(void);

void watchdog_adapter_refresh(void);

#endif
