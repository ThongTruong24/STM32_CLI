#include "board_link.h"
#include <stdio.h>
#include <string.h>
#include "main.h"
#include "msgbus.h"
#include "param.h"
#include "drv_uart.h"
#include "drv_spi.h"
#include "drv_i2c.h"
#include "board_config_msg.h"
#include "transport_frame_msg.h"
#include "bus_request_msg.h"
#include "led_status_msg.h"
#include "board_config.h"
#include "protocol.h"
#include "commander.h"

static uint32_t g_board_config_sequence;
static uint32_t g_transport_sequence;
static uint32_t g_bus_request_sequence;
static protocol_parser_t g_uart1_parser;
static protocol_parser_t g_spi1_parser;
static protocol_parser_t g_spi2_parser;
static protocol_parser_t g_i2c1_parser;
static protocol_parser_t g_i2c2_parser;

static uint32_t protocol_timeout_ms(void)
{
    return (uint32_t)param_get(PARAM_PROTO_TIMEOUT_MS);
}

static uint8_t bus_enabled(board_bus_t bus, uint8_t instance)
{
    if (bus == BOARD_BUS_UART) {
        return drv_uart_is_enabled(instance);
    }

    if (bus == BOARD_BUS_SPI) {
        return drv_spi_is_enabled(instance);
    }

    if (bus == BOARD_BUS_I2C) {
        return drv_i2c_is_enabled(instance);
    }

    return 0;
}

void board_link_init(void)
{
    g_board_config_sequence = 0;
    g_transport_sequence = 0;
    g_bus_request_sequence = 0;
    protocol_parser_init(&g_uart1_parser);
    protocol_parser_init(&g_spi1_parser);
    protocol_parser_init(&g_spi2_parser);
    protocol_parser_init(&g_i2c1_parser);
    protocol_parser_init(&g_i2c2_parser);
}

static protocol_parser_t *select_parser(board_bus_t bus, uint8_t instance)
{
    if ((bus == BOARD_BUS_UART) && (instance == 1U)) {
        return &g_uart1_parser;
    }

    if ((bus == BOARD_BUS_SPI) && (instance == 1U)) {
        return &g_spi1_parser;
    }

    if ((bus == BOARD_BUS_SPI) && (instance == 2U)) {
        return &g_spi2_parser;
    }

    if ((bus == BOARD_BUS_I2C) && (instance == 1U)) {
        return &g_i2c1_parser;
    }

    if ((bus == BOARD_BUS_I2C) && (instance == 2U)) {
        return &g_i2c2_parser;
    }

    return 0;
}

static void print_hex_payload(const protocol_frame_t *frame)
{
    char line[32];
    uint8_t i;

    snprintf(line, sizeof(line), "rx topic %u len %u:", (unsigned int)frame->topic, frame->len);
    commander_write(line);

    for (i = 0; i < frame->len; i++) {
        snprintf(line, sizeof(line), " %02X", frame->payload[i]);
        commander_write(line);
    }

    commander_write("\r\n");
}

static void encode_led_status_payload(const led_status_msg_t *status, uint8_t *payload)
{
    payload[0] = status->led_id;
    payload[1] = status->state;
    payload[2] = status->blinking;
    payload[3] = status->reserved;
    payload[4] = (uint8_t)(status->hz & 0xFFU);
    payload[5] = (uint8_t)(status->hz >> 8);
    payload[6] = (uint8_t)(status->remaining_count & 0xFFU);
    payload[7] = (uint8_t)(status->remaining_count >> 8);
}

static void print_led_status(const uint8_t *payload, uint8_t len)
{
    uint16_t hz;
    uint16_t remaining;
    char line[64];

    if ((payload == 0) || (len < LED_STATUS_MSG_SIZE)) {
        return;
    }

    hz = (uint16_t)payload[4] | ((uint16_t)payload[5] << 8);
    remaining = (uint16_t)payload[6] | ((uint16_t)payload[7] << 8);

    snprintf(line, sizeof(line), "led status: %s blinking=%u hz=%u remaining=%u\r\n",
             (payload[1] == LED_STATE_ON) ? "on" : "off",
             (unsigned int)payload[2],
             (unsigned int)hz,
             (unsigned int)remaining);
    commander_write(line);
}

static void send_response_frame(board_bus_t bus, uint8_t instance, topic_id_t topic,
                                const uint8_t *payload, uint8_t len)
{
    uint8_t frame[PROTOCOL_FRAME_MAX_LEN];
    uint8_t frame_len;

    frame_len = protocol_encode_frame(topic, payload, len, frame, sizeof(frame));

    if (frame_len == 0U) {
        return;
    }

    if (bus == BOARD_BUS_UART) {
        (void)drv_uart_write(instance, frame, frame_len, protocol_timeout_ms());
    } else if (bus == BOARD_BUS_SPI) {
        (void)drv_spi_write(instance, frame, frame_len, protocol_timeout_ms());
    } else if (bus == BOARD_BUS_I2C) {
        (void)drv_i2c_slave_write(instance, frame, frame_len, protocol_timeout_ms());
    }
}

static void service_data_request_frame(board_bus_t bus, uint8_t instance, const protocol_frame_t *frame)
{
    led_status_msg_t led_status;
    uint8_t payload[LED_STATUS_MSG_SIZE];
    topic_id_t requested_topic;

    if ((frame == 0) || (frame->len < 3U)) {
        return;
    }

    requested_topic = (topic_id_t)frame->payload[0];

    if (requested_topic == TOPIC_LED_STATUS) {
        if (msgbus_copy(TOPIC_LED_STATUS, &led_status, sizeof(led_status), 0) != 0U) {
            encode_led_status_payload(&led_status, payload);
            send_response_frame(bus, instance, TOPIC_LED_STATUS, payload, LED_STATUS_MSG_SIZE);
        }
    }
}

static void feed_protocol_byte_from(board_bus_t bus, uint8_t instance, protocol_parser_t *parser, uint8_t byte)
{
    protocol_frame_t frame;

    if (protocol_parse_byte(parser, byte, &frame) != 0U) {
        if (frame.topic == TOPIC_DATA_REQUEST) {
            service_data_request_frame(bus, instance, &frame);
        } else if ((frame.topic < TOPIC_MAX) && (frame.len <= TOPIC_MSG_MAX_SIZE)) {
            (void)msgbus_publish(frame.topic, frame.payload, frame.len);
        }

        print_hex_payload(&frame);

        if (frame.topic == TOPIC_LED_STATUS) {
            print_led_status(frame.payload, frame.len);
        }
    }
}

static void feed_protocol_bytes_from(board_bus_t bus, uint8_t instance, protocol_parser_t *parser,
                                     const uint8_t *data, uint8_t len)
{
    uint8_t i;

    for (i = 0; i < len; i++) {
        feed_protocol_byte_from(bus, instance, parser, data[i]);
    }
}

static uint8_t send_transport_frame(const transport_frame_msg_t *msg)
{
    uint8_t frame[PROTOCOL_FRAME_MAX_LEN];
    uint8_t rx_frame[PROTOCOL_FRAME_MAX_LEN];
    uint8_t frame_len;
    uint8_t ok = 0;

    if (bus_enabled((board_bus_t)msg->bus, msg->instance) == 0U) {
        commander_write("tx blocked: bus disabled\r\n");
        return 0;
    }

    frame_len = protocol_encode_frame((topic_id_t)msg->topic, msg->payload, msg->len, frame, sizeof(frame));

    if (frame_len == 0U) {
        return 0;
    }

    switch (msg->bus) {
    case BOARD_BUS_UART: {
        ok = drv_uart_write(msg->instance, frame, frame_len, protocol_timeout_ms());
        break;
    }

    case BOARD_BUS_SPI: {
        protocol_parser_t *parser = select_parser((board_bus_t)msg->bus, msg->instance);

        memset(rx_frame, 0, sizeof(rx_frame));
        ok = drv_spi_transfer(msg->instance, frame, rx_frame, frame_len, protocol_timeout_ms());

        if ((ok != 0U) && (parser != 0)) {
            feed_protocol_bytes_from((board_bus_t)msg->bus, msg->instance, parser, rx_frame, frame_len);
        }
        break;
    }

    case BOARD_BUS_I2C: {
        ok = drv_i2c_master_write(msg->instance, msg->i2c_addr, frame, frame_len, protocol_timeout_ms());
        break;
    }

    default:
        break;
    }

    return ok;
}

static uint8_t build_request_payload(const bus_request_msg_t *request, uint8_t *payload, uint8_t *len)
{
    if ((request == 0) || (payload == 0) || (len == 0)) {
        return 0;
    }

    if (request->request_len > BUS_REQUEST_PAYLOAD_MAX_LEN) {
        return 0;
    }

    payload[0] = request->request_topic;
    payload[1] = request->response_len;
    payload[2] = request->request_len;

    if (request->request_len > 0U) {
        memcpy(&payload[3], request->request_payload, request->request_len);
    }

    *len = (uint8_t)(request->request_len + 3U);
    return 1;
}

static uint8_t service_bus_request(const bus_request_msg_t *request)
{
    uint8_t payload[BUS_REQUEST_PAYLOAD_MAX_LEN + 3U];
    uint8_t tx_frame[PROTOCOL_FRAME_MAX_LEN];
    uint8_t rx_frame[PROTOCOL_FRAME_MAX_LEN];
    uint8_t payload_len;
    uint8_t tx_len;
    uint8_t transfer_len;
    uint8_t ok = 0;

    if ((request == 0) || (request->response_len > PROTOCOL_FRAME_MAX_LEN)) {
        return 0;
    }

    if (bus_enabled((board_bus_t)request->bus, request->instance) == 0U) {
        commander_write("request blocked: bus disabled\r\n");
        return 0;
    }

    memset(tx_frame, 0, sizeof(tx_frame));

    if (build_request_payload(request, payload, &payload_len) == 0U) {
        return 0;
    }

    tx_len = protocol_encode_frame(TOPIC_DATA_REQUEST, payload, payload_len, tx_frame, sizeof(tx_frame));

    if (tx_len == 0U) {
        return 0;
    }

    switch ((board_bus_t)request->bus) {
    case BOARD_BUS_UART: {
        ok = drv_uart_write(request->instance, tx_frame, tx_len, protocol_timeout_ms());
        break;
    }

    case BOARD_BUS_SPI: {
        memset(rx_frame, 0, sizeof(rx_frame));
        transfer_len = (request->response_len > tx_len) ? request->response_len : tx_len;
        ok = drv_spi_transfer(request->instance, tx_frame, rx_frame, transfer_len, protocol_timeout_ms());

        if (ok != 0U) {
            board_link_rx_bytes((board_bus_t)request->bus, request->instance, rx_frame, transfer_len);
        }
        break;
    }

    case BOARD_BUS_I2C: {
        ok = drv_i2c_master_write(request->instance, request->i2c_addr, tx_frame, tx_len,
                                  protocol_timeout_ms());

        if ((ok != 0U) && (request->response_len > 0U)) {
            memset(rx_frame, 0, sizeof(rx_frame));
            ok = drv_i2c_master_read(request->instance, request->i2c_addr, rx_frame,
                                     request->response_len, protocol_timeout_ms());

            if (ok != 0U) {
                board_link_rx_bytes((board_bus_t)request->bus, request->instance, rx_frame,
                                    request->response_len);
            }
        }
        break;
    }

    default:
        break;
    }

    return ok;
}

void board_link_update(void)
{
    board_config_msg_t msg;
    transport_frame_msg_t transport_msg;
    bus_request_msg_t request_msg;

    if (msgbus_copy(TOPIC_BOARD_CONFIG, &msg, sizeof(msg), &g_board_config_sequence) != 0U) {
        (void)board_config_apply(&msg);
    }

    if (msgbus_copy(TOPIC_TRANSPORT_FRAME, &transport_msg, sizeof(transport_msg), &g_transport_sequence) != 0U) {
        if (send_transport_frame(&transport_msg) != 0U) {
            commander_write("tx ok\r\n");
        } else {
            commander_write("tx err\r\n");
        }
    }

    if (msgbus_copy(TOPIC_BUS_REQUEST, &request_msg, sizeof(request_msg), &g_bus_request_sequence) != 0U) {
        if (service_bus_request(&request_msg) != 0U) {
            commander_write("request ok\r\n");
        } else {
            commander_write("request err\r\n");
        }
    }
}

void board_link_rx_byte(board_bus_t bus, uint8_t instance, uint8_t byte)
{
    protocol_parser_t *parser = select_parser(bus, instance);

    if (parser != 0) {
        feed_protocol_byte_from(bus, instance, parser, byte);
    }
}

void board_link_rx_bytes(board_bus_t bus, uint8_t instance, const uint8_t *data, uint8_t len)
{
    protocol_parser_t *parser = select_parser(bus, instance);

    if ((parser != 0) && (data != 0)) {
        feed_protocol_bytes_from(bus, instance, parser, data, len);
    }
}

uint8_t board_link_receive_frame(board_bus_t bus, uint8_t instance, uint8_t i2c_addr, uint8_t len)
{
    uint8_t rx_frame[PROTOCOL_FRAME_MAX_LEN];
    uint8_t ok = 0;

    if ((len == 0U) || (len > PROTOCOL_FRAME_MAX_LEN)) {
        return 0;
    }

    if (bus_enabled(bus, instance) == 0U) {
        commander_write("rx blocked: bus disabled\r\n");
        return 0;
    }

    memset(rx_frame, 0, sizeof(rx_frame));

    if (bus == BOARD_BUS_SPI) {
        ok = drv_spi_read(instance, rx_frame, len, protocol_timeout_ms());
    } else if (bus == BOARD_BUS_I2C) {
        ok = drv_i2c_master_read(instance, i2c_addr, rx_frame, len, protocol_timeout_ms());
    } else {
        return 0;
    }

    if (ok == 0U) {
        return 0;
    }

    board_link_rx_bytes(bus, instance, rx_frame, len);
    return 1;
}
