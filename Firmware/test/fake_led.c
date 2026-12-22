#include "fakes.h"
#include "led_port.h"

static led_color_t current_color;

led_color_t fake_led_color(void) {
    return current_color;
}

void led_port_set(led_color_t color) {
    current_color = color;
}
