#include <stdint.h>

#include "status_led.h"
#include "test.h"

static void heartbeat_is_green_during_the_first_half_period(void) {
    CHECK_EQ(LED_COLOR_GREEN, status_led_heartbeat(0U), "at 0 ms");
    CHECK_EQ(LED_COLOR_GREEN, status_led_heartbeat(511U), "at 511 ms, the last ms of the half");
}

static void heartbeat_is_off_during_the_second_half_period(void) {
    CHECK_EQ(LED_COLOR_OFF, status_led_heartbeat(512U), "at 512 ms, the first ms of the half");
    CHECK_EQ(LED_COLOR_OFF, status_led_heartbeat(1023U), "at 1023 ms");
}

static void heartbeat_repeats_every_full_period(void) {
    CHECK_EQ(LED_COLOR_GREEN, status_led_heartbeat(1024U), "at 1024 ms");
    CHECK_EQ(LED_COLOR_OFF, status_led_heartbeat(1536U), "at 1536 ms");
    CHECK_EQ(LED_COLOR_GREEN, status_led_heartbeat(2048U), "at 2048 ms");
}

static void heartbeat_keeps_its_rhythm_when_the_millisecond_counter_wraps(void) {
    CHECK_EQ(LED_COLOR_OFF, status_led_heartbeat(UINT32_MAX), "at the last counter value");
    CHECK_EQ(LED_COLOR_GREEN, status_led_heartbeat(0U), "right after the wrap");
    CHECK_EQ(LED_COLOR_OFF, status_led_heartbeat(UINT32_MAX - 511U),
             "at the start of the last half period before the wrap");
    CHECK_EQ(LED_COLOR_GREEN, status_led_heartbeat(UINT32_MAX - 512U),
             "at the end of the half period before that");
}

void run_status_led_tests(void) {
    heartbeat_is_green_during_the_first_half_period();
    heartbeat_is_off_during_the_second_half_period();
    heartbeat_repeats_every_full_period();
    heartbeat_keeps_its_rhythm_when_the_millisecond_counter_wraps();
}
