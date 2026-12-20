#include "clock_port.h"
#include "stm32g4xx_hal.h"

uint32_t clock_port_now_ms(void) {
    return HAL_GetTick();
}
