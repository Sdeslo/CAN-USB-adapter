#include "status_led.h"

#include "led_port.h"

#define ERROR_SHOWN_MS (1000U)
#define BLINK_OFF_MS (50U)
#define BLINK_PERIOD_MS (100U)

static bool is_showing_error;
static uint32_t error_since_ms;
static bool is_blinking;
static uint32_t blink_since_ms;

void status_led_init(void) {
    is_showing_error = false;
    is_blinking = false;
}

/* A blink in progress is not restarted, so steady traffic blinks instead of staying dark. */
void status_led_frame(uint32_t now_ms) {
    if (!is_blinking || ((now_ms - blink_since_ms) >= BLINK_PERIOD_MS)) {
        is_blinking = true;
        blink_since_ms = now_ms;
    }
}

void status_led_error(uint32_t now_ms) {
    is_showing_error = true;
    error_since_ms = now_ms;
}

void status_led_update(bool is_open, uint32_t now_ms) {
    if (is_showing_error && ((now_ms - error_since_ms) >= ERROR_SHOWN_MS)) {
        is_showing_error = false;
    }
    if (is_blinking && ((now_ms - blink_since_ms) >= BLINK_PERIOD_MS)) {
        is_blinking = false;
    }

    led_color_t color = is_open ? LED_GREEN : LED_BLUE;
    if (is_showing_error) {
        color = LED_RED;
    } else if (is_open && is_blinking && ((now_ms - blink_since_ms) < BLINK_OFF_MS)) {
        color = LED_OFF;
    }
    led_port_set(color);
}
