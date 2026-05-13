#ifndef DRV_UART_H
#define DRV_UART_H

#include <stdint.h>

uint8_t drv_uart_is_enabled(uint8_t instance);
uint8_t drv_uart_write(uint8_t instance, const uint8_t *data, uint8_t len, uint32_t timeout_ms);

#endif
