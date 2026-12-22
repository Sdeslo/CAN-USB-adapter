#include <stdbool.h>

#include "led_port.h"
#include "main.h"

static void set_pin(GPIO_TypeDef *port, uint16_t pin, bool is_lit) {
    HAL_GPIO_WritePin(port, pin, is_lit ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

void led_port_set(led_color_t color) {
    set_pin(Red_Status_LED_GPIO_Port, Red_Status_LED_Pin, color == LED_RED);
    set_pin(Green_Status_LED_GPIO_Port, Green_Status_LED_Pin, color == LED_GREEN);
    set_pin(Blue_Status_LED_GPIO_Port, Blue_Status_LED_Pin, color == LED_BLUE);
}
