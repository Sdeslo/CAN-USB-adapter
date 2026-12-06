#include "clock_port.h"
#include "fakes.h"

static uint32_t current_ms;

void fake_clock_set_ms(uint32_t now_ms) {
    current_ms = now_ms;
}

uint32_t clock_port_now_ms(void) {
    return current_ms;
}
