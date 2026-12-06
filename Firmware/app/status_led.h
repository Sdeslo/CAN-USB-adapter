#ifndef STATUS_LED_H
#define STATUS_LED_H

#include <stdint.h>

#include "led_port.h"

/* A power of two, so the blink pattern stays regular when the millisecond counter wraps. */
#define STATUS_LED_HEARTBEAT_HALF_PERIOD_MS 512U

/* Colour of the "firmware is running" blink at the given time: green, then off, and so on. */
led_color_t status_led_heartbeat(uint32_t now_ms);

#endif
