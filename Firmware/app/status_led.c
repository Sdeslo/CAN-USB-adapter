#include "status_led.h"

/* The counter wraps at 2^32; the pattern only stays regular if the half period divides it. */
_Static_assert((UINT32_MAX % STATUS_LED_HEARTBEAT_HALF_PERIOD_MS) ==
                   (STATUS_LED_HEARTBEAT_HALF_PERIOD_MS - 1U),
               "The heartbeat half period must divide 2^32.");

led_color_t status_led_heartbeat(uint32_t now_ms) {
    const uint32_t half_period_index = now_ms / STATUS_LED_HEARTBEAT_HALF_PERIOD_MS;

    if ((half_period_index % 2U) == 0U) {
        return LED_COLOR_GREEN;
    }
    return LED_COLOR_OFF;
}
