#include "app.h"

#include "clock_port.h"
#include "led_port.h"
#include "status_led.h"

void app_init(void) {
    led_port_set(LED_COLOR_OFF);
}

void app_step(void) {
    led_port_set(status_led_heartbeat(clock_port_now_ms()));
}
