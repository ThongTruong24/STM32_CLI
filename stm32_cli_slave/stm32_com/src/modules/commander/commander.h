#ifndef COMMANDER_H
#define COMMANDER_H

#include <stdint.h>
#include "stm32f1xx_hal.h"

void commander_init(UART_HandleTypeDef *uart);
void commander_rx_byte(uint8_t byte);
void commander_update(void);
void commander_write(const char *text);

#endif
