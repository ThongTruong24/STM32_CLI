#include "console_port.h"
#include "uart_port.h"

#define CONSOLE_UART_INSTANCE 2U

uint8_t console_port_write(const uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    if ((data == 0) || (len == 0U) || (len > 255U)) {
        return 0;
    }

    return uart_port_write(CONSOLE_UART_INSTANCE, data, (uint8_t)len, timeout_ms);
}
