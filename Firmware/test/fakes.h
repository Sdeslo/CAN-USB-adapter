#ifndef FAKES_H
#define FAKES_H

#include <stdint.h>

#include "led_port.h"

/* Fake clock: the test chooses what clock_port_now_ms() returns. */
void fake_clock_set_ms(uint32_t now_ms);

/* Fake LED: remembers what the code under test asked for. */
void fake_led_reset(void);
led_color_t fake_led_last_color(void);
unsigned fake_led_call_count(void);

#endif
