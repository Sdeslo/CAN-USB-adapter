#ifndef LED_PORT_H
#define LED_PORT_H

typedef enum {
    LED_OFF,
    LED_RED,
    LED_GREEN,
    LED_BLUE,
} led_color_t;

/* The status LED. */
void led_port_set(led_color_t color);

#endif
