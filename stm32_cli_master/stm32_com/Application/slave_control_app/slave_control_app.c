#include "slave_control_app.h"
#include <string.h>
#include "message_manager.h"
#include "param.h"
#include "cli_app.h"
#include "device_manager.h"
#include "led_app.h"
#include "led_control_msg.h"
#include "../gps_app/gps.h"

#ifndef SLAVE_CONTROL_APP_ENABLE_BUS_SLAVE
#define SLAVE_CONTROL_APP_ENABLE_BUS_SLAVE 0U
#endif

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
    if (SLAVE_CONTROL_APP_ENABLE_BUS_SLAVE != 0U) {
        device_manager_slave_start();
    }
    cli_app_init();
}

static void dispatch_event(const message_manager_event_t *event)
{
    led_control_msg_t led_msg;

    if (event == 0) {
        return;
    }

    if (event->topic == TOPIC_LED_CONTROL) {
        if (event->size > sizeof(led_msg)) {
            return;
        }

        memset(&led_msg, 0, sizeof(led_msg));
        memcpy(&led_msg, event->data, event->size);
        led_app_handle_control(&led_msg);
        return;
    }

    (void)device_manager_handle_event(event->topic, event->data, event->size);
}

static void dispatch_next_event(void)
{
    message_manager_event_t event;

    if (message_manager_dequeue_any(&event) != 0U) {
        dispatch_event(&event);
    }
}

void slave_control_app_loop(void)
{
    cli_app_update();
    dispatch_next_event();
    device_manager_update();
    gps_app_update();
    led_app_update();
}

void slave_control_app_cli_rx_byte(uint8_t byte)
{
    cli_app_rx_byte(byte);
}

uint8_t slave_control_app_bus_uart_rx_enabled(uint8_t instance)
{
    if (instance == 1U) {
        return (param_get(PARAM_UART1_EN) != 0) ? 1U : 0U;
    }

    return 0;
}

void slave_control_app_bus_uart_rx_byte(uint8_t instance, uint8_t byte)
{
    if (slave_control_app_bus_uart_rx_enabled(instance) == 0U) {
        return;
    }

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
