#ifndef STATUS_LED_H
#define STATUS_LED_H

#include <stdbool.h>
#include <stdint.h>

/* Blue while the channel is closed, green while it is open, blinking off when frames pass,
   red for a while after an error. */
void status_led_init(void);
void status_led_frame(uint32_t now_ms);
void status_led_error(uint32_t now_ms);
void status_led_update(bool is_open, uint32_t now_ms);

#endif
