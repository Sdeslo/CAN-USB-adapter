#include <stdbool.h>

#include "led_port.h"
#include "main.h"

/* The LED is common-anode on 3.3 V, so a colour lights when its pin is driven low. */
static void write_colour(GPIO_TypeDef *port, uint16_t pin, bool lit) {
    HAL_GPIO_WritePin(port, pin, lit ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

void led_port_set(led_color_t color) {
    write_colour(Red_Status_LED_GPIO_Port, Red_Status_LED_Pin, (color & LED_COLOR_RED) != 0U);
    write_colour(Green_Status_LED_GPIO_Port, Green_Status_LED_Pin, (color & LED_COLOR_GREEN) != 0U);
    write_colour(Blue_Status_LED_GPIO_Port, Blue_Status_LED_Pin, (color & LED_COLOR_BLUE) != 0U);
}
