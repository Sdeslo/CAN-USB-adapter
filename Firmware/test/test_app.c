#include "app.h"
#include "fakes.h"
#include "test.h"

static void init_switches_the_led_off(void) {
    fake_led_reset();

    app_init();

    CHECK_EQ(1U, fake_led_call_count(), "init sets the LED once");
    CHECK_EQ(LED_COLOR_OFF, fake_led_last_color(), "init leaves the LED off");
}

static void step_shows_the_heartbeat_colour_for_the_current_time(void) {
    fake_led_reset();

    fake_clock_set_ms(100U);
    app_step();
    CHECK_EQ(LED_COLOR_GREEN, fake_led_last_color(), "first half period");

    fake_clock_set_ms(600U);
    app_step();
    CHECK_EQ(LED_COLOR_OFF, fake_led_last_color(), "second half period");
}

void run_app_tests(void) {
    init_switches_the_led_off();
    step_shows_the_heartbeat_colour_for_the_current_time();
}
