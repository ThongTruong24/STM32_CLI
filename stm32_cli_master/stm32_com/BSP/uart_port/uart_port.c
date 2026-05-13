#include "uart_port.h"
#include "param.h"
#include "stm32_uart_driver.h"

uint8_t uart_port_is_enabled(uint8_t instance)
{
    if (instance == 1U) {
        return (param_get(PARAM_UART1_EN) != 0) ? 1U : 0U;
    }

    if (instance == 2U) {
        return 1U;
    }

    return 0;
}

uint8_t uart_port_write(uint8_t instance, const uint8_t *data, uint8_t len, uint32_t timeout_ms)
{
    if ((data == 0) || (len == 0U) || (uart_port_is_enabled(instance) == 0U)) {
        return 0;
    }

    return stm32_uart_driver_write(instance, data, len, timeout_ms);
}
