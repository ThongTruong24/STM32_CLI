#include "device_manager.h"
#include <string.h>
#include "board_config.h"
#include "bus_receive_msg.h"
#include "bus_request_msg.h"
#include "device_io.h"
#include "device_log.h"
#include "protocol_service.h"
#include "param.h"
#include "request_service.h"
#include "transport_manager.h"
#include "transport_frame_msg.h"

static uint8_t board_config_will_change(const board_config_msg_t *msg)
{
    int32_t current = -1;
    int32_t desired;

    if (msg == 0) {
        return 0;
    }

    desired = (int32_t)(msg->action == BOARD_CONFIG_ENABLE);

    if (msg->bus == BOARD_BUS_UART) {
        if (msg->instance == 1U) {
            current = param_get(PARAM_UART1_EN);
        }
    } else if (msg->bus == BOARD_BUS_SPI) {
        if (msg->instance == 1U) {
            current = param_get(PARAM_SPI1_EN);
        } else if (msg->instance == 2U) {
            current = param_get(PARAM_SPI2_EN);
        }
    } else if (msg->bus == BOARD_BUS_I2C) {
        if (msg->instance == 1U) {
            current = param_get(PARAM_I2C1_EN);
        } else if (msg->instance == 2U) {
            current = param_get(PARAM_I2C2_EN);
        }
    }

    return (current != desired) ? 1U : 0U;
}

void device_manager_init(void)
{
    protocol_service_init();
    request_service_init();
    device_io_init();
}

void device_manager_update(void)
{
    device_io_update();
    request_service_update();
}

uint8_t device_manager_handle_event(topic_id_t topic, const void *data, uint8_t size)
{
    board_config_msg_t board_config_msg;
    transport_frame_msg_t transport_msg;
    bus_request_msg_t request_msg;
    bus_receive_msg_t receive_msg;

    switch (topic) {
    case TOPIC_BOARD_CONFIG:
        if ((data == 0) || (size > sizeof(board_config_msg))) {
            return 0;
        }
        memset(&board_config_msg, 0, sizeof(board_config_msg));
        memcpy(&board_config_msg, data, size);
        if (board_config_will_change(&board_config_msg) == 0U) {
            return 1;
        }
        device_io_reset_bus((board_bus_t)board_config_msg.bus, board_config_msg.instance);
        if (board_config_apply(&board_config_msg) != 0U) {
            device_io_reset_bus((board_bus_t)board_config_msg.bus, board_config_msg.instance);
            return 1;
        }
        return 0;

    case TOPIC_TRANSPORT_FRAME:
        if ((data == 0) || (size > sizeof(transport_msg))) {
            return 0;
        }
        memset(&transport_msg, 0, sizeof(transport_msg));
        memcpy(&transport_msg, data, size);
        if (transport_manager_send_frame(&transport_msg) != 0U) {
            device_log_write("tx ok\r\n");
            return 1;
        }
        device_log_write("tx err\r\n");
        return 0;

    case TOPIC_BUS_REQUEST:
        if ((data == 0) || (size > sizeof(request_msg))) {
            return 0;
        }
        memset(&request_msg, 0, sizeof(request_msg));
        memcpy(&request_msg, data, size);
        if (request_service_process_bus_request(&request_msg) != 0U) {
            if (request_msg.bus == BOARD_BUS_UART) {
                device_log_write("request sent, waiting uart response\r\n");
            } else {
                device_log_write("request ok\r\n");
            }
            return 1;
        }
        device_log_write("request err\r\n");
        return 0;

    case TOPIC_BUS_RECEIVE:
        if ((data == 0) || (size > sizeof(receive_msg))) {
            return 0;
        }
        memset(&receive_msg, 0, sizeof(receive_msg));
        memcpy(&receive_msg, data, size);
        if (device_io_receive_frame((board_bus_t)receive_msg.bus, receive_msg.instance,
                                    receive_msg.i2c_addr, receive_msg.len) != 0U) {
            device_log_write("rx read ok\r\n");
            return 1;
        }
        device_log_write("rx read err\r\n");
        return 0;

    default:
        break;
    }

    return 0;
}

void device_manager_rx_byte(board_bus_t bus, uint8_t instance, uint8_t byte)
{
    device_io_rx_byte(bus, instance, byte);
}

void device_manager_rx_bytes(board_bus_t bus, uint8_t instance, const uint8_t *data, uint8_t len)
{
    device_io_rx_bytes(bus, instance, data, len);
}

uint8_t device_manager_receive_frame(board_bus_t bus, uint8_t instance, uint8_t i2c_addr,
                                     uint8_t len)
{
    return device_io_receive_frame(bus, instance, i2c_addr, len);
}

void device_manager_slave_start(void)
{
    device_io_slave_start();
}

void device_manager_spi_txrx_complete(uint8_t instance)
{
    device_io_spi_txrx_complete(instance);
}

void device_manager_i2c_rx_complete(uint8_t instance)
{
    device_io_i2c_rx_complete(instance);
}

void device_manager_i2c_tx_complete(uint8_t instance)
{
    device_io_i2c_tx_complete(instance);
}

void device_manager_bus_error(void)
{
    device_io_bus_error();
}
