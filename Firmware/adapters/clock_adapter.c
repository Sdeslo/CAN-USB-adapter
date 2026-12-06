#include "clock_port.h"
#include "main.h"

uint32_t clock_port_now_ms(void) {
    return HAL_GetTick();
}
