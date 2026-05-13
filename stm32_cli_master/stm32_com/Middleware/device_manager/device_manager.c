#include "device_manager.h"
#include <string.h>
#include "message_manager.h"
#include "param.h"
#include "console_port.h"
#include "system_time_port.h"
#include "uart_port.h"
#include "spi_port.h"
#include "i2c_port.h"
#include "board_config_msg.h"
#include "transport_frame_msg.h"
#include "bus_request_msg.h"
#include "led_status_msg.h"
#include "board_config.h"
#include "protocol.h"
#include "ringbuffer.h"

static uint32_t g_board_config_sequence;
static uint32_t g_transport_sequence;
static uint32_t g_bus_request_sequence;
static uint8_t g_uart_request_pending;
static uint8_t g_uart1_rx_overflow;
static topic_id_t g_uart_request_topic;
static uint32_t g_uart_request_start_ms;
static protocol_parser_t g_uart1_parser;
static protocol_parser_t g_spi1_parser;
static protocol_parser_t g_spi2_parser;
static protocol_parser_t g_i2c1_parser;
static protocol_parser_t g_i2c2_parser;

#define SLAVE_FRAME_LEN 11U
#define UART1_RX_BUFFER_SIZE 128U

static uint8_t g_uart1_rx_storage[UART1_RX_BUFFER_SIZE];
static ringbuffer_t g_uart1_rx_buffer;
static uint8_t g_spi1_rx_frame[SLAVE_FRAME_LEN];
static uint8_t g_spi1_tx_frame[SLAVE_FRAME_LEN];
static uint8_t g_i2c1_rx_frame[SLAVE_FRAME_LEN];
static uint8_t g_i2c1_tx_frame[SLAVE_FRAME_LEN];

static uint32_t protocol_timeout_ms(void)
{
    return (uint32_t)param_get(PARAM_PROTO_TIMEOUT_MS);
}

static void write_u32(uint32_t value)
{
    char text[10];
    uint8_t pos = 0;

    do {
        text[pos++] = (char)('0' + (value % 10U));
        value /= 10U;
    } while ((value != 0U) && (pos < sizeof(text)));

    while (pos > 0U) {
        pos--;
        (void)console_port_write((const uint8_t *)&text[pos], 1U, 50U);
    }
}

static void write_hex_byte(uint8_t value)
{
    static const char hex[] = "0123456789ABCDEF";
    char text[3];

    text[0] = ' ';
    text[1] = hex[value >> 4];
    text[2] = hex[value & 0x0FU];
    (void)console_port_write((const uint8_t *)text, sizeof(text), 50U);
}

static void device_manager_write(const char *text)
{
    size_t len;

    if (text != 0) {
        len = strlen(text);
        (void)console_port_write((const uint8_t *)text, (uint16_t)len, 50U);
    }
}

static uint8_t bus_enabled(board_bus_t bus, uint8_t instance)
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

void device_manager_init(void)
{
    g_board_config_sequence = 0;
    g_transport_sequence = 0;
    g_bus_request_sequence = 0;
    g_uart_request_pending = 0;
    g_uart1_rx_overflow = 0;
    g_uart_request_topic = TOPIC_MAX;
    g_uart_request_start_ms = 0;
    protocol_parser_init(&g_uart1_parser);
    protocol_parser_init(&g_spi1_parser);
    protocol_parser_init(&g_spi2_parser);
    protocol_parser_init(&g_i2c1_parser);
    protocol_parser_init(&g_i2c2_parser);
    ringbuffer_init(&g_uart1_rx_buffer, g_uart1_rx_storage, sizeof(g_uart1_rx_storage));
    memset(g_spi1_rx_frame, 0, sizeof(g_spi1_rx_frame));
    memset(g_spi1_tx_frame, 0, sizeof(g_spi1_tx_frame));
    memset(g_i2c1_rx_frame, 0, sizeof(g_i2c1_rx_frame));
    memset(g_i2c1_tx_frame, 0, sizeof(g_i2c1_tx_frame));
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
    uint8_t i;

    device_manager_write("rx topic ");
    write_u32((uint32_t)frame->topic);
    device_manager_write(" len ");
    write_u32(frame->len);
    device_manager_write(":");

    for (i = 0; i < frame->len; i++) {
        write_hex_byte(frame->payload[i]);
    }

    device_manager_write("\r\n");
}

static void print_bus_bytes(const char *prefix, const uint8_t *data, uint8_t len)
{
    uint8_t i;

    if ((prefix == 0) || (data == 0)) {
        return;
    }

    device_manager_write(prefix);

    for (i = 0; i < len; i++) {
        write_hex_byte(data[i]);
    }

    device_manager_write("\r\n");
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

static void prepare_led_status_response_buffers(void)
{
    led_status_msg_t led_status;
    uint8_t payload[LED_STATUS_MSG_SIZE];
    uint8_t frame_len;

    if (message_manager_copy(TOPIC_LED_STATUS, &led_status, sizeof(led_status), 0) == 0U) {
        return;
    }

    encode_led_status_payload(&led_status, payload);

    frame_len = protocol_encode_frame(TOPIC_LED_STATUS, payload, LED_STATUS_MSG_SIZE,
                                      g_spi1_tx_frame, sizeof(g_spi1_tx_frame));

    if (frame_len < sizeof(g_spi1_tx_frame)) {
        memset(&g_spi1_tx_frame[frame_len], 0, sizeof(g_spi1_tx_frame) - frame_len);
    }

    frame_len = protocol_encode_frame(TOPIC_LED_STATUS, payload, LED_STATUS_MSG_SIZE,
                                      g_i2c1_tx_frame, sizeof(g_i2c1_tx_frame));

    if (frame_len < sizeof(g_i2c1_tx_frame)) {
        memset(&g_i2c1_tx_frame[frame_len], 0, sizeof(g_i2c1_tx_frame) - frame_len);
    }
}

static void print_led_status(const uint8_t *payload, uint8_t len)
{
    uint16_t hz;
    uint16_t remaining;

    if ((payload == 0) || (len < LED_STATUS_MSG_SIZE)) {
        return;
    }

    hz = (uint16_t)payload[4] | ((uint16_t)payload[5] << 8);
    remaining = (uint16_t)payload[6] | ((uint16_t)payload[7] << 8);

    device_manager_write("led status: ");
    device_manager_write((payload[1] == LED_STATE_ON) ? "on" : "off");
    device_manager_write(" blinking=");
    write_u32(payload[2]);
    device_manager_write(" hz=");
    write_u32(hz);
    device_manager_write(" remaining=");
    write_u32(remaining);
    device_manager_write("\r\n");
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
        (void)uart_port_write(instance, frame, frame_len, protocol_timeout_ms());
    } else if (bus == BOARD_BUS_SPI) {
        if ((instance == 1U) && (frame_len <= sizeof(g_spi1_tx_frame)) &&
            (spi_port_is_slave(1) != 0U)) {
            memset(g_spi1_tx_frame, 0, sizeof(g_spi1_tx_frame));
            memcpy(g_spi1_tx_frame, frame, frame_len);
        } else {
            (void)spi_port_write(instance, frame, frame_len, protocol_timeout_ms());
        }
    } else if (bus == BOARD_BUS_I2C) {
        if ((instance == 1U) && (frame_len <= sizeof(g_i2c1_tx_frame))) {
            memset(g_i2c1_tx_frame, 0, sizeof(g_i2c1_tx_frame));
            memcpy(g_i2c1_tx_frame, frame, frame_len);
            (void)i2c_port_start_slave_transmit_it(1, g_i2c1_tx_frame, sizeof(g_i2c1_tx_frame));
        } else {
            (void)i2c_port_slave_write(instance, frame, frame_len, protocol_timeout_ms());
        }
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
        if (message_manager_copy(TOPIC_LED_STATUS, &led_status, sizeof(led_status), 0) != 0U) {
            encode_led_status_payload(&led_status, payload);
            send_response_frame(bus, instance, TOPIC_LED_STATUS, payload, LED_STATUS_MSG_SIZE);
        }
    }
}

static void feed_protocol_byte_from(board_bus_t bus, uint8_t instance, protocol_parser_t *parser, uint8_t byte)
{
    protocol_frame_t frame;

    if ((bus == BOARD_BUS_UART) && (instance == 1U) && (g_uart_request_pending != 0U)) {
        device_manager_write("uart1 rx");
        write_hex_byte(byte);
        device_manager_write("\r\n");
    }

    if (protocol_parse_byte(parser, byte, &frame) != 0U) {
        if (frame.topic == TOPIC_DATA_REQUEST) {
            service_data_request_frame(bus, instance, &frame);
        } else if ((frame.topic < TOPIC_MAX) && (frame.len <= TOPIC_MSG_MAX_SIZE)) {
            (void)message_manager_publish(frame.topic, frame.payload, frame.len);
        }

        if ((bus == BOARD_BUS_UART) && (instance == 1U) &&
            (g_uart_request_pending != 0U) && (frame.topic == g_uart_request_topic)) {
            g_uart_request_pending = 0;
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

static void service_uart1_rx_buffer(void)
{
    uint8_t byte;

    if (g_uart1_rx_overflow != 0U) {
        g_uart1_rx_overflow = 0;
        device_manager_write("uart1 rx overflow\r\n");
    }

    while (ringbuffer_pop(&g_uart1_rx_buffer, &byte) != 0U) {
        feed_protocol_byte_from(BOARD_BUS_UART, 1, &g_uart1_parser, byte);
    }
}

static uint8_t send_transport_frame(const transport_frame_msg_t *msg)
{
    uint8_t frame[PROTOCOL_FRAME_MAX_LEN];
    uint8_t rx_frame[PROTOCOL_FRAME_MAX_LEN];
    uint8_t frame_len;
    uint8_t ok = 0;

    if (bus_enabled((board_bus_t)msg->bus, msg->instance) == 0U) {
        device_manager_write("tx blocked: bus disabled\r\n");
        return 0;
    }

    frame_len = protocol_encode_frame((topic_id_t)msg->topic, msg->payload, msg->len, frame, sizeof(frame));

    if (frame_len == 0U) {
        return 0;
    }

    switch (msg->bus) {
    case BOARD_BUS_UART: {
        print_bus_bytes("uart1 tx:", frame, frame_len);
        ok = uart_port_write(msg->instance, frame, frame_len, protocol_timeout_ms());
        break;
    }

    case BOARD_BUS_SPI: {
        protocol_parser_t *parser = select_parser((board_bus_t)msg->bus, msg->instance);

        memset(rx_frame, 0, sizeof(rx_frame));
        ok = spi_port_transfer(msg->instance, frame, rx_frame, frame_len, protocol_timeout_ms());

        if ((ok != 0U) && (parser != 0)) {
            feed_protocol_bytes_from((board_bus_t)msg->bus, msg->instance, parser, rx_frame, frame_len);
        }
        break;
    }

    case BOARD_BUS_I2C: {
        ok = i2c_port_master_write(msg->instance, msg->i2c_addr, frame, frame_len, protocol_timeout_ms());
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
        device_manager_write("request blocked: bus disabled\r\n");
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
        print_bus_bytes("uart1 tx:", tx_frame, tx_len);
        ok = uart_port_write(request->instance, tx_frame, tx_len, protocol_timeout_ms());
        if (ok != 0U) {
            g_uart_request_pending = 1;
            g_uart_request_topic = (topic_id_t)request->request_topic;
            g_uart_request_start_ms = system_time_port_get_ms();
        }
        break;
    }

    case BOARD_BUS_SPI: {
        memset(rx_frame, 0, sizeof(rx_frame));
        transfer_len = (request->response_len > tx_len) ? request->response_len : tx_len;
        ok = spi_port_transfer(request->instance, tx_frame, rx_frame, transfer_len, protocol_timeout_ms());

        if (ok != 0U) {
            device_manager_rx_bytes((board_bus_t)request->bus, request->instance, rx_frame, transfer_len);
        }
        break;
    }

    case BOARD_BUS_I2C: {
        ok = i2c_port_master_write(request->instance, request->i2c_addr, tx_frame, tx_len,
                                  protocol_timeout_ms());

        if ((ok != 0U) && (request->response_len > 0U)) {
            memset(rx_frame, 0, sizeof(rx_frame));
            ok = i2c_port_master_read(request->instance, request->i2c_addr, rx_frame,
                                     request->response_len, protocol_timeout_ms());

            if (ok != 0U) {
                device_manager_rx_bytes((board_bus_t)request->bus, request->instance, rx_frame,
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

void device_manager_update(void)
{
    board_config_msg_t msg;
    transport_frame_msg_t transport_msg;
    bus_request_msg_t request_msg;

    service_uart1_rx_buffer();

    if (message_manager_copy(TOPIC_BOARD_CONFIG, &msg, sizeof(msg), &g_board_config_sequence) != 0U) {
        (void)board_config_apply(&msg);
    }

    prepare_led_status_response_buffers();

    if (message_manager_copy(TOPIC_TRANSPORT_FRAME, &transport_msg, sizeof(transport_msg), &g_transport_sequence) != 0U) {
        if (send_transport_frame(&transport_msg) != 0U) {
            device_manager_write("tx ok\r\n");
        } else {
            device_manager_write("tx err\r\n");
        }
    }

    if (message_manager_copy(TOPIC_BUS_REQUEST, &request_msg, sizeof(request_msg), &g_bus_request_sequence) != 0U) {
        if (service_bus_request(&request_msg) != 0U) {
            if (request_msg.bus == BOARD_BUS_UART) {
                device_manager_write("request sent, waiting uart response\r\n");
            } else {
                device_manager_write("request ok\r\n");
            }
        } else {
            device_manager_write("request err\r\n");
        }
    }

    if ((g_uart_request_pending != 0U) &&
        ((system_time_port_get_ms() - g_uart_request_start_ms) >= protocol_timeout_ms())) {
        g_uart_request_pending = 0;
        device_manager_write("request timeout: no uart response\r\n");
    }
}

void device_manager_rx_byte(board_bus_t bus, uint8_t instance, uint8_t byte)
{
    protocol_parser_t *parser = select_parser(bus, instance);

    if ((bus == BOARD_BUS_UART) && (instance == 1U)) {
        if (ringbuffer_push(&g_uart1_rx_buffer, byte) == 0U) {
            g_uart1_rx_overflow = 1;
        }
        return;
    }

    if (parser != 0) {
        feed_protocol_byte_from(bus, instance, parser, byte);
    }
}

void device_manager_rx_bytes(board_bus_t bus, uint8_t instance, const uint8_t *data, uint8_t len)
{
    protocol_parser_t *parser = select_parser(bus, instance);

    if ((parser != 0) && (data != 0)) {
        feed_protocol_bytes_from(bus, instance, parser, data, len);
    }
}

void device_manager_slave_start(void)
{
    if (spi_port_is_slave(1) != 0U) {
        (void)spi_port_start_slave_transfer_it(1, g_spi1_tx_frame, g_spi1_rx_frame,
                                               sizeof(g_spi1_rx_frame));
    }

    (void)i2c_port_start_slave_receive_it(1, g_i2c1_rx_frame, sizeof(g_i2c1_rx_frame));
}

void device_manager_spi_txrx_complete(uint8_t instance)
{
    if (instance == 1U) {
        device_manager_rx_bytes(BOARD_BUS_SPI, 1, g_spi1_rx_frame, sizeof(g_spi1_rx_frame));
        memset(g_spi1_rx_frame, 0, sizeof(g_spi1_rx_frame));
        (void)spi_port_start_slave_transfer_it(1, g_spi1_tx_frame, g_spi1_rx_frame,
                                               sizeof(g_spi1_rx_frame));
    }
}

void device_manager_i2c_rx_complete(uint8_t instance)
{
    if (instance == 1U) {
        device_manager_rx_bytes(BOARD_BUS_I2C, 1, g_i2c1_rx_frame, sizeof(g_i2c1_rx_frame));
        memset(g_i2c1_rx_frame, 0, sizeof(g_i2c1_rx_frame));
    }
}

void device_manager_i2c_tx_complete(uint8_t instance)
{
    if (instance == 1U) {
        (void)i2c_port_start_slave_receive_it(1, g_i2c1_rx_frame, sizeof(g_i2c1_rx_frame));
    }
}

void device_manager_bus_error(void)
{
    if (spi_port_is_slave(1) != 0U) {
        (void)spi_port_abort_it(1);
        (void)spi_port_start_slave_transfer_it(1, g_spi1_tx_frame, g_spi1_rx_frame,
                                               sizeof(g_spi1_rx_frame));
    }

    (void)i2c_port_start_slave_receive_it(1, g_i2c1_rx_frame, sizeof(g_i2c1_rx_frame));
}

uint8_t device_manager_receive_frame(board_bus_t bus, uint8_t instance, uint8_t i2c_addr, uint8_t len)
{
    uint8_t rx_frame[PROTOCOL_FRAME_MAX_LEN];
    uint8_t ok = 0;

    if ((len == 0U) || (len > PROTOCOL_FRAME_MAX_LEN)) {
        return 0;
    }

    if (bus_enabled(bus, instance) == 0U) {
        device_manager_write("rx blocked: bus disabled\r\n");
        return 0;
    }

    memset(rx_frame, 0, sizeof(rx_frame));

    if (bus == BOARD_BUS_SPI) {
        ok = spi_port_read(instance, rx_frame, len, protocol_timeout_ms());
    } else if (bus == BOARD_BUS_I2C) {
        ok = i2c_port_master_read(instance, i2c_addr, rx_frame, len, protocol_timeout_ms());
    } else {
        return 0;
    }

    if (ok == 0U) {
        return 0;
    }

    device_manager_rx_bytes(bus, instance, rx_frame, len);
    return 1;
}
