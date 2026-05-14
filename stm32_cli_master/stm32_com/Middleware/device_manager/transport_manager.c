#include "transport_manager.h"
#include <string.h>
#include "device_io.h"
#include "device_log.h"
#include "i2c_port.h"
#include "param.h"
#include "protocol.h"
#include "protocol_service.h"
#include "request_service.h"
#include "spi_port.h"
#include "uart_port.h"

uint8_t transport_manager_bus_enabled(board_bus_t bus, uint8_t instance)
{
    if (bus == BOARD_BUS_UART) {
        if ((instance == 1U) &&
            (param_get(PARAM_UART1_PROTOCOL) != UART1_PROTOCOL_SLAVE_CONTROL)) {
            return 0;
        }

        return uart_port_is_enabled(instance);
    }

    if (bus == BOARD_BUS_SPI) {
        return spi_port_is_enabled(instance);
    }

    if (bus == BOARD_BUS_I2C) {
        return i2c_port_is_enabled(instance);
    }

    return 0;
}

uint8_t transport_manager_send_frame(const transport_frame_msg_t *msg)
{
    uint8_t frame[PROTOCOL_FRAME_MAX_LEN];
    uint8_t rx_frame[PROTOCOL_FRAME_MAX_LEN];
    uint8_t frame_len;
    uint8_t ok = 0;

    if (msg == 0) {
        return 0;
    }

    if (transport_manager_bus_enabled((board_bus_t)msg->bus, msg->instance) == 0U) {
        device_log_write("tx blocked: bus disabled\r\n");
        return 0;
    }

    frame_len = protocol_encode_frame((topic_id_t)msg->topic, msg->payload, msg->len, frame,
                                      sizeof(frame));

    if (frame_len == 0U) {
        return 0;
    }

    switch (msg->bus) {
    case BOARD_BUS_UART:
        device_log_bus_bytes("uart1 tx:", frame, frame_len);
        ok = uart_port_write(msg->instance, frame, frame_len, request_service_timeout_ms());
        break;

    case BOARD_BUS_SPI:
        memset(rx_frame, 0, sizeof(rx_frame));
        ok = spi_port_transfer(msg->instance, frame, rx_frame, frame_len,
                               request_service_timeout_ms());

        if (ok != 0U) {
            protocol_service_feed_bytes((board_bus_t)msg->bus, msg->instance, rx_frame,
                                        frame_len);
        }
        break;

    case BOARD_BUS_I2C:
        ok = i2c_port_master_write(msg->instance, msg->i2c_addr, frame, frame_len,
                                   request_service_timeout_ms());
        break;

    default:
        break;
    }

    return ok;
}

void transport_manager_send_response_frame(board_bus_t bus, uint8_t instance, topic_id_t topic,
                                           const uint8_t *payload, uint8_t len)
{
    uint8_t frame[PROTOCOL_FRAME_MAX_LEN];
    uint8_t frame_len;

    frame_len = protocol_encode_frame(topic, payload, len, frame, sizeof(frame));

    if (frame_len == 0U) {
        return;
    }

    if (bus == BOARD_BUS_UART) {
        (void)uart_port_write(instance, frame, frame_len, request_service_timeout_ms());
    } else if (bus == BOARD_BUS_SPI) {
        if ((instance == 1U) && (spi_port_is_slave(1) != 0U)) {
            device_io_set_slave_response_frame(bus, instance, frame, frame_len, 0);
        } else {
            (void)spi_port_write(instance, frame, frame_len, request_service_timeout_ms());
        }
    } else if (bus == BOARD_BUS_I2C) {
        if (instance == 1U) {
            device_io_set_slave_response_frame(bus, instance, frame, frame_len, 1);
        } else {
            (void)i2c_port_slave_write(instance, frame, frame_len, request_service_timeout_ms());
        }
    }
}

uint8_t transport_manager_send_request_frame(const bus_request_msg_t *request,
                                             const uint8_t *tx_frame, uint8_t tx_len)
{
    uint8_t rx_frame[PROTOCOL_FRAME_MAX_LEN];
    uint8_t transfer_len;
    uint8_t ok = 0;

    if ((request == 0) || (tx_frame == 0) || (tx_len == 0U)) {
        return 0;
    }

    switch ((board_bus_t)request->bus) {
    case BOARD_BUS_UART:
        device_log_bus_bytes("uart1 tx:", tx_frame, tx_len);
        ok = uart_port_write(request->instance, tx_frame, tx_len, request_service_timeout_ms());
        break;

    case BOARD_BUS_SPI:
        memset(rx_frame, 0, sizeof(rx_frame));
        transfer_len = (request->response_len > tx_len) ? request->response_len : tx_len;
        ok = spi_port_transfer(request->instance, tx_frame, rx_frame, transfer_len,
                               request_service_timeout_ms());

        if (ok != 0U) {
            protocol_service_feed_bytes((board_bus_t)request->bus, request->instance, rx_frame,
                                        transfer_len);
        }
        break;

    case BOARD_BUS_I2C:
        ok = i2c_port_master_write(request->instance, request->i2c_addr, tx_frame, tx_len,
                                   request_service_timeout_ms());

        if ((ok != 0U) && (request->response_len > 0U)) {
            memset(rx_frame, 0, sizeof(rx_frame));
            ok = i2c_port_master_read(request->instance, request->i2c_addr, rx_frame,
                                      request->response_len, request_service_timeout_ms());

            if (ok != 0U) {
                protocol_service_feed_bytes((board_bus_t)request->bus, request->instance,
                                            rx_frame, request->response_len);
            }
        }
        break;

    default:
        break;
    }

    return ok;
}
