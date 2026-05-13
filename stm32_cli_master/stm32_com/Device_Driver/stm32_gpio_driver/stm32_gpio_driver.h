#ifndef STM32_GPIO_DRIVER_H
#define STM32_GPIO_DRIVER_H

#include "stm32f1xx_hal.h"

void stm32_gpio_driver_write(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state);
void stm32_gpio_driver_toggle(GPIO_TypeDef *port, uint16_t pin);

#endif
