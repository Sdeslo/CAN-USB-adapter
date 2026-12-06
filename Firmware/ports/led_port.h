#ifndef LED_PORT_H
#define LED_PORT_H

#include <stdint.h>

/* Colour bits of the RGB status LED. Combine them with | to mix colours. */
typedef uint32_t led_color_t;

#define LED_COLOR_OFF 0U
#define LED_COLOR_RED 1U
#define LED_COLOR_GREEN 2U
#define LED_COLOR_BLUE 4U

/* Shows exactly these colours on the status LED; every colour not listed is switched off. */
void led_port_set(led_color_t color);

#endif
