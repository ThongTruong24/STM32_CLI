#include "protocol_service.h"
#include "device_log.h"
#include "led_status_msg.h"
#include "message_manager.h"
#include "protocol.h"
#include "request_service.h"

static protocol_parser_t g_uart1_parser;
static protocol_parser_t g_spi1_parser;
static protocol_parser_t g_spi2_parser;
static protocol_parser_t g_i2c1_parser;
static protocol_parser_t g_i2c2_parser;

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

    device_log_write("rx topic ");
    device_log_u32((uint32_t)frame->topic);
    device_log_write(" len ");
    device_log_u32(frame->len);
    device_log_write(":");

    for (i = 0; i < frame->len; i++) {
        device_log_hex_byte(frame->payload[i]);
    }

    device_log_write("\r\n");
}

void protocol_service_init(void)
{
    protocol_parser_init(&g_uart1_parser);
    protocol_parser_init(&g_spi1_parser);
    protocol_parser_init(&g_spi2_parser);
    protocol_parser_init(&g_i2c1_parser);
    protocol_parser_init(&g_i2c2_parser);
}

void protocol_service_reset_bus(board_bus_t bus, uint8_t instance)
{
    protocol_parser_t *parser = select_parser(bus, instance);

    if (parser != 0) {
        protocol_parser_init(parser);
    }
}

void protocol_service_feed_byte(board_bus_t bus, uint8_t instance, uint8_t byte)
{
    protocol_parser_t *parser = select_parser(bus, instance);
    protocol_frame_t frame;

    if (parser == 0) {
        return;
    }

    if (protocol_parse_byte(parser, byte, &frame) == 0U) {
        return;
    }

    if (frame.topic == TOPIC_DATA_REQUEST) {
        request_service_handle_data_request(bus, instance, &frame);
    } else if (frame.topic == TOPIC_LED_CONTROL) {
        (void)message_manager_enqueue(frame.topic, frame.payload, frame.len);
    } else if ((frame.topic < TOPIC_MAX) && (frame.len <= TOPIC_MSG_MAX_SIZE)) {
        (void)message_manager_publish(frame.topic, frame.payload, frame.len);
    }

    if ((bus == BOARD_BUS_UART) && (instance == 1U)) {
        request_service_match_uart_response(frame.topic);
    }

    print_hex_payload(&frame);

    if (frame.topic == TOPIC_LED_STATUS) {
        request_service_print_led_status(frame.payload, frame.len);
    }
}

void protocol_service_feed_bytes(board_bus_t bus, uint8_t instance, const uint8_t *data,
                                 uint8_t len)
{
    uint8_t i;

    if (data == 0) {
        return;
    }

    for (i = 0; i < len; i++) {
        protocol_service_feed_byte(bus, instance, data[i]);
    }
}
