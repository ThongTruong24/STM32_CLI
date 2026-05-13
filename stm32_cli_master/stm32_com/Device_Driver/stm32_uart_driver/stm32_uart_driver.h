#ifndef STM32_UART_DRIVER_H
#define STM32_UART_DRIVER_H

#include <stdint.h>
#include "stm32f1xx_hal.h"

UART_HandleTypeDef *stm32_uart_driver_get_handle(uint8_t instance);
uint8_t stm32_uart_driver_write(uint8_t instance, const uint8_t *data, uint8_t len,
                                uint32_t timeout_ms);
uint8_t stm32_uart_driver_init(uint8_t instance);
uint8_t stm32_uart_driver_deinit(uint8_t instance);

#endif
