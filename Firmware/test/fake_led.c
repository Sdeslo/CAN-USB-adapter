#include "fakes.h"
#include "led_port.h"

static led_color_t last_color;
static unsigned call_count;

void fake_led_reset(void) {
    last_color = LED_COLOR_OFF;
    call_count = 0U;
}

led_color_t fake_led_last_color(void) {
    return last_color;
}

unsigned fake_led_call_count(void) {
    return call_count;
}

void led_port_set(led_color_t color) {
    last_color = color;
    call_count++;
}
