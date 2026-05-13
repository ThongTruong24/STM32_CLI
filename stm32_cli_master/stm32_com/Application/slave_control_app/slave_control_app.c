#include "slave_control_app.h"
#include "message_manager.h"
#include "param.h"
#include "cli_app.h"
#include "device_manager.h"
#include "led_app.h"
#include "../gps_app/gps.h"

static uart1_protocol_t uart1_protocol(void)
{
    int32_t protocol = param_get(PARAM_UART1_PROTOCOL);

    if (protocol == UART1_PROTOCOL_GPS_BN220) {
        return UART1_PROTOCOL_GPS_BN220;
    }

    return UART1_PROTOCOL_SLAVE_CONTROL;
}

void slave_control_app_init(void)
{
    message_manager_init();
    param_init();
    led_app_init();
    gps_app_init();
    device_manager_init();
    cli_app_init();
}

void slave_control_app_loop(void)
{
    cli_app_update();
    device_manager_update();
    gps_app_update();
    led_app_update();
}

void slave_control_app_cli_rx_byte(uint8_t byte)
{
    cli_app_rx_byte(byte);
}

void slave_control_app_bus_uart_rx_byte(uint8_t instance, uint8_t byte)
{
    if ((instance == 1U) && (uart1_protocol() == UART1_PROTOCOL_GPS_BN220)) {
        gps_app_rx_byte(byte);
    } else {
        device_manager_rx_byte(BOARD_BUS_UART, instance, byte);
    }
}

void slave_control_app_spi_txrx_complete(uint8_t instance)
{
    device_manager_spi_txrx_complete(instance);
}

void slave_control_app_i2c_rx_complete(uint8_t instance)
{
    device_manager_i2c_rx_complete(instance);
}

void slave_control_app_i2c_tx_complete(uint8_t instance)
{
    device_manager_i2c_tx_complete(instance);
}

void slave_control_app_bus_error(void)
{
    device_manager_bus_error();
}
