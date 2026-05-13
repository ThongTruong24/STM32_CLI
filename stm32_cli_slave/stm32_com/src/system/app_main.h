#ifndef APP_MAIN_H
#define APP_MAIN_H

#include "stm32f1xx_hal.h"

void app_main_init(UART_HandleTypeDef *debug_uart);
void app_main_loop(void);
void app_uart_rx_complete(UART_HandleTypeDef *huart);
void app_uart_error(UART_HandleTypeDef *huart);

#endif
