#include "main.h"
#include "termination_port.h"

void termination_port_set(bool is_enabled) {
    HAL_GPIO_WritePin(Termination_CTRL_GPIO_Port, Termination_CTRL_Pin,
                      is_enabled ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
