#include "drv_uart.h"
#include "main.h"
#include "param.h"

extern UART_HandleTypeDef huart1;

static UART_HandleTypeDef *select_uart(uint8_t instance)
{
    if (instance == 1U) {
        return &huart1;
    }

    return 0;
}

uint8_t drv_uart_is_enabled(uint8_t instance)
{
    if (instance == 1U) {
        return (param_get(PARAM_UART1_EN) != 0) ? 1U : 0U;
    }

    return 0;
}

uint8_t drv_uart_write(uint8_t instance, const uint8_t *data, uint8_t len, uint32_t timeout_ms)
{
    UART_HandleTypeDef *uart = select_uart(instance);

    if ((uart == 0) || (data == 0) || (len == 0U) || (drv_uart_is_enabled(instance) == 0U)) {
        return 0;
    }

    return (HAL_UART_Transmit(uart, (uint8_t *)data, len, timeout_ms) == HAL_OK) ? 1U : 0U;
}
