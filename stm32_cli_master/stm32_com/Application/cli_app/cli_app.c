#include "cli_app.h"
#include <string.h>
#include "ringbuffer.h"
#include "message_manager.h"
#include "param.h"
#include "console_port.h"
#include "system_time_port.h"
#include "led_control_msg.h"
#include "board_config_msg.h"
#include "link_status_msg.h"
#include "pc_command_msg.h"
#include "transport_frame_msg.h"
#include "bus_request_msg.h"
#include "device_manager.h"
#include "../gps_app/gps.h"

#define CLI_APP_RX_BUFFER_SIZE 128
#define CLI_APP_LINE_SIZE 80
#define CLI_APP_AUTO_EXEC_MS 50U
#define CLI_APP_WRITE_TIMEOUT_MS 50U

static uint8_t g_rx_storage[CLI_APP_RX_BUFFER_SIZE];
static ringbuffer_t g_rx_buffer;
static char g_line[CLI_APP_LINE_SIZE];
static uint8_t g_line_len;
static uint32_t g_last_byte_ms;
static link_status_msg_t g_link_status;

static uint8_t ascii_to_nibble(char c, uint8_t *value)
{
    if ((c >= '0') && (c <= '9')) {
        *value = (uint8_t)(c - '0');
        return 1;
    }

    if ((c >= 'a') && (c <= 'f')) {
        *value = (uint8_t)(c - 'a' + 10);
        return 1;
    }

    if ((c >= 'A') && (c <= 'F')) {
        *value = (uint8_t)(c - 'A' + 10);
        return 1;
    }

    return 0;
}

static void write_raw(const char *text)
{
    size_t len;

    if (text != 0) {
        len = strlen(text);
        (void)console_port_write((const uint8_t *)text, (uint16_t)len, CLI_APP_WRITE_TIMEOUT_MS);
    }
}

void cli_app_write(const char *text)
{
    write_raw(text);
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
        (void)console_port_write((const uint8_t *)&text[pos], 1U, CLI_APP_WRITE_TIMEOUT_MS);
    }
}

static void write_i32(int32_t value)
{
    uint32_t magnitude;

    if (value < 0) {
        write_raw("-");
        magnitude = (uint32_t)(-(value + 1)) + 1U;
    } else {
        magnitude = (uint32_t)value;
    }

    write_u32(magnitude);
}

static void write_fixed_e7(int32_t value)
{
    uint32_t magnitude;
    uint32_t fraction;
    uint32_t divisor = 1000000UL;

    if (value < 0) {
        write_raw("-");
        magnitude = (uint32_t)(-(value + 1)) + 1U;
    } else {
        magnitude = (uint32_t)value;
    }

    write_u32(magnitude / 10000000UL);
    write_raw(".");

    fraction = magnitude % 10000000UL;

    while (divisor > 0UL) {
        write_u32(fraction / divisor);
        fraction %= divisor;
        divisor /= 10UL;
    }
}

static void write_field_or_dash(const char *text)
{
    if ((text != 0) && (text[0] != '\0')) {
        write_raw(text);
    } else {
        write_raw("-");
    }
}

static void write_char_or_dash(char value)
{
    if (value != '\0') {
        (void)console_port_write((const uint8_t *)&value, 1U, CLI_APP_WRITE_TIMEOUT_MS);
    } else {
        write_raw("-");
    }
}

static uint8_t streq(const char *a, const char *b)
{
    return (strcmp(a, b) == 0) ? 1U : 0U;
}

static uint8_t parse_u32_limit(const char *token, uint32_t max_value, uint32_t *value)
{
    uint32_t parsed = 0;
    uint8_t base = 10;
    uint8_t digit;

    if ((token == 0) || (value == 0)) {
        return 0;
    }

    if ((token[0] == '0') && ((token[1] == 'x') || (token[1] == 'X'))) {
        base = 16;
        token += 2;
    }

    if (*token == '\0') {
        return 0;
    }

    while (*token != '\0') {
        if (base == 16U) {
            if (ascii_to_nibble(*token, &digit) == 0U) {
                return 0;
            }
        } else if ((*token >= '0') && (*token <= '9')) {
            digit = (uint8_t)(*token - '0');
        } else {
            return 0;
        }

        if ((digit >= base) || (parsed > ((max_value - digit) / base))) {
            return 0;
        }

        parsed = (parsed * base) + digit;
        token++;
    }

    *value = parsed;
    return 1;
}

static uint8_t parse_u16(const char *token, uint16_t *value)
{
    uint32_t parsed;

    if ((value == 0) || (parse_u32_limit(token, 65535U, &parsed) == 0U)) {
        return 0;
    }

    *value = (uint16_t)parsed;
    return 1;
}

static uint8_t parse_i32(const char *token, int32_t *value)
{
    uint32_t parsed;
    uint8_t negative = 0;
    uint32_t limit = 2147483647UL;

    if ((token == 0) || (value == 0)) {
        return 0;
    }

    if (*token == '-') {
        negative = 1;
        token++;
        limit = 2147483648UL;
    }

    if (parse_u32_limit(token, limit, &parsed) == 0U) {
        return 0;
    }

    if (negative != 0U) {
        *value = (parsed == 2147483648UL) ? INT32_MIN : -(int32_t)parsed;
    } else {
        *value = (int32_t)parsed;
    }

    return 1;
}

static uint8_t parse_bus(const char *token, board_bus_t *bus, uint8_t *instance)
{
    uint32_t parsed;

    if ((token == 0) || (bus == 0) || (instance == 0)) {
        return 0;
    }

    if (strncmp(token, "i2c", 3) == 0) {
        *bus = BOARD_BUS_I2C;
        if (parse_u32_limit(&token[3], 255U, &parsed) == 0U) {
            return 0;
        }
        *instance = (uint8_t)parsed;
        return 1;
    }

    if (strncmp(token, "spi", 3) == 0) {
        *bus = BOARD_BUS_SPI;
        if (parse_u32_limit(&token[3], 255U, &parsed) == 0U) {
            return 0;
        }
        *instance = (uint8_t)parsed;
        return 1;
    }

    if (strncmp(token, "uart", 4) == 0) {
        *bus = BOARD_BUS_UART;
        if (parse_u32_limit(&token[4], 255U, &parsed) == 0U) {
            return 0;
        }
        *instance = (uint8_t)parsed;
        return 1;
    }

    return 0;
}

static uint8_t parse_u8(const char *token, uint8_t *value);

static const char *uart1_protocol_name(int32_t protocol)
{
    if (protocol == UART1_PROTOCOL_GPS_BN220) {
        return "gps_bn220";
    }

    return "slave_control";
}

static uint8_t parse_uart1_protocol(const char *token, uart1_protocol_t *protocol)
{
    uint8_t value;

    if ((token == 0) || (protocol == 0)) {
        return 0;
    }

    if ((streq(token, "slave") != 0U) || (streq(token, "slave_control") != 0U)) {
        *protocol = UART1_PROTOCOL_SLAVE_CONTROL;
        return 1;
    }

    if ((streq(token, "gps") != 0U) || (streq(token, "gps_bn220") != 0U) ||
        (streq(token, "bn220") != 0U)) {
        *protocol = UART1_PROTOCOL_GPS_BN220;
        return 1;
    }

    if (parse_u8(token, &value) == 0U) {
        return 0;
    }

    if (value == UART1_PROTOCOL_SLAVE_CONTROL) {
        *protocol = UART1_PROTOCOL_SLAVE_CONTROL;
        return 1;
    }

    if (value == UART1_PROTOCOL_GPS_BN220) {
        *protocol = UART1_PROTOCOL_GPS_BN220;
        return 1;
    }

    return 0;
}

static void publish_pc_command(topic_id_t topic, int argc, char **argv)
{
    pc_command_msg_t msg;
    int i;

    memset(&msg, 0, sizeof(msg));
    msg.topic = topic;
    msg.argc = (argc > PC_COMMAND_MAX_ARGS) ? PC_COMMAND_MAX_ARGS : (uint8_t)argc;

    for (i = 0; i < msg.argc; i++) {
        strncpy(msg.argv[i], argv[i], PC_COMMAND_ARG_LEN - 1U);
    }

    (void)message_manager_publish(TOPIC_LINK_COMMAND, &msg, sizeof(msg));
}

static void handle_led(int argc, char **argv)
{
    led_control_msg_t msg;

    if (argc < 2) {
        write_raw("usage: led on|off|toggle|blink <hz> <count>\r\n");
        return;
    }

    memset(&msg, 0, sizeof(msg));
    msg.led_id = 0;

    if (streq(argv[1], "on") != 0U) {
        msg.command = LED_CMD_ON;
    } else if (streq(argv[1], "off") != 0U) {
        msg.command = LED_CMD_OFF;
    } else if (streq(argv[1], "toggle") != 0U) {
        msg.command = LED_CMD_TOGGLE;
    } else if (streq(argv[1], "blink") != 0U) {
        msg.command = LED_CMD_BLINK_HZ_COUNT;
        msg.hz = 1U;
        msg.count = 0U;

        if ((argc >= 3) && (parse_u16(argv[2], &msg.hz) == 0U)) {
            write_raw("err: bad hz\r\n");
            return;
        }

        if ((argc >= 4) && (parse_u16(argv[3], &msg.count) == 0U)) {
            write_raw("err: bad count\r\n");
            return;
        }
    } else {
        write_raw("err: unknown led command\r\n");
        return;
    }

    (void)message_manager_publish(TOPIC_LED_CONTROL, &msg, sizeof(msg));
    publish_pc_command(TOPIC_LED_CONTROL, argc, argv);
    write_raw("ok\r\n");
}

static void encode_led_payload(const led_control_msg_t *led, uint8_t *payload)
{
    payload[0] = led->led_id;
    payload[1] = led->command;
    payload[2] = (uint8_t)(led->period_ms & 0xFFU);
    payload[3] = (uint8_t)(led->period_ms >> 8);
    payload[4] = (uint8_t)(led->hz & 0xFFU);
    payload[5] = (uint8_t)(led->hz >> 8);
    payload[6] = (uint8_t)(led->count & 0xFFU);
    payload[7] = (uint8_t)(led->count >> 8);
}

static void handle_board(int argc, char **argv)
{
    board_config_msg_t msg;

    if (argc < 3) {
        write_raw("usage: board i2c1|i2c2|spi1|spi2|uart1|uart2 enable|disable\r\n");
        return;
    }

    if (parse_bus(argv[1], &msg.bus, &msg.instance) == 0U) {
        write_raw("err: unknown bus\r\n");
        return;
    }

    if (streq(argv[2], "enable") != 0U) {
        msg.action = BOARD_CONFIG_ENABLE;
    } else if (streq(argv[2], "disable") != 0U) {
        msg.action = BOARD_CONFIG_DISABLE;
    } else {
        write_raw("err: expected enable or disable\r\n");
        return;
    }

    if ((msg.bus == BOARD_BUS_UART) && (msg.instance == 2U) && (msg.action == BOARD_CONFIG_DISABLE)) {
        write_raw("err: uart2 is commander link\r\n");
        return;
    }

    (void)message_manager_publish(TOPIC_BOARD_CONFIG, &msg, sizeof(msg));
    publish_pc_command(TOPIC_BOARD_CONFIG, argc, argv);
    write_raw("ok\r\n");
}

static void handle_uart1(int argc, char **argv)
{
    uart1_protocol_t protocol;
    int32_t current;

    if (argc < 2) {
        write_raw("usage: uart1 protocol [0|1|slave|gps]\r\n");
        write_raw("       uart1 status\r\n");
        return;
    }

    if (streq(argv[1], "protocol") != 0U) {
        if (argc < 3) {
            current = param_get(PARAM_UART1_PROTOCOL);
            write_raw("UART1_PROTOCOL ");
            write_i32(current);
            write_raw(" ");
            write_raw(uart1_protocol_name(current));
            write_raw("\r\n");
            return;
        }

        if (parse_uart1_protocol(argv[2], &protocol) == 0U) {
            write_raw("err: protocol must be 0 slave_control or 1 gps_bn220\r\n");
            return;
        }

        if (param_set(PARAM_UART1_PROTOCOL, (int32_t)protocol) == 0U) {
            write_raw("err: protocol set failed\r\n");
            return;
        }

        write_raw("ok UART1_PROTOCOL ");
        write_i32((int32_t)protocol);
        write_raw(" ");
        write_raw(uart1_protocol_name((int32_t)protocol));
        write_raw("\r\n");
        return;
    }

    if (streq(argv[1], "status") != 0U) {
        current = param_get(PARAM_UART1_PROTOCOL);
        write_raw("UART1_EN ");
        write_i32(param_get(PARAM_UART1_EN));
        write_raw("\r\nUART1_PROTOCOL ");
        write_i32(current);
        write_raw(" ");
        write_raw(uart1_protocol_name(current));
        write_raw("\r\n");
        return;
    }

    write_raw("err: unknown uart1 command\r\n");
}

static void handle_topic(int argc, char **argv)
{
    topic_id_t topic;
    uint8_t topic_value;

    if (argc < 2) {
        write_raw("usage: topic <id> <args...>\r\n");
        return;
    }

    if (parse_u8(argv[1], &topic_value) == 0U) {
        write_raw("err: bad topic\r\n");
        return;
    }

    topic = (topic_id_t)topic_value;

    if (topic == TOPIC_LED_CONTROL) {
        handle_led(argc - 1, &argv[1]);
    } else if (topic == TOPIC_BOARD_CONFIG) {
        handle_board(argc - 1, &argv[1]);
    } else {
        publish_pc_command(topic, argc, argv);
        write_raw("ok\r\n");
    }
}

static uint8_t parse_u8(const char *token, uint8_t *value)
{
    uint32_t parsed;

    if ((value == 0) || (parse_u32_limit(token, 255U, &parsed) == 0U)) {
        return 0;
    }

    *value = (uint8_t)parsed;
    return 1;
}

static uint8_t parse_payload(int argc, char **argv, int start_index, transport_frame_msg_t *msg)
{
    int i;
    uint8_t value;

    msg->len = 0;

    for (i = start_index; i < argc; i++) {
        if (msg->len >= TRANSPORT_PAYLOAD_MAX_LEN) {
            write_raw("err: payload too long\r\n");
            return 0;
        }

        if (parse_u8(argv[i], &value) == 0U) {
            write_raw("err: payload byte must be 0..255 or 0x00..0xFF\r\n");
            return 0;
        }

        msg->payload[msg->len++] = value;
    }

    return 1;
}

static void handle_frame(int argc, char **argv)
{
    transport_frame_msg_t msg;
    board_bus_t bus;
    uint8_t topic;
    int payload_start_index;

    if (argc < 3) {
        write_raw("usage: frame uart1 <topic> <bytes...>\r\n");
        write_raw("       frame spi1|spi2 <topic> <bytes...>\r\n");
        write_raw("       frame i2c1|i2c2 <addr7> <topic> <bytes...>\r\n");
        return;
    }

    memset(&msg, 0, sizeof(msg));

    if (parse_bus(argv[1], &bus, &msg.instance) == 0U) {
        write_raw("err: unknown bus\r\n");
        return;
    }

    msg.bus = (uint8_t)bus;

    if (msg.bus == BOARD_BUS_UART) {
        if (msg.instance != 1U) {
            write_raw("err: uart frame tx supports uart1; uart2 is commander\r\n");
            return;
        }

        if (parse_u8(argv[2], &topic) == 0U) {
            write_raw("err: bad topic\r\n");
            return;
        }

        payload_start_index = 3;
    } else if (msg.bus == BOARD_BUS_SPI) {
        if ((msg.instance != 1U) && (msg.instance != 2U)) {
            write_raw("err: bad spi instance\r\n");
            return;
        }

        if (parse_u8(argv[2], &topic) == 0U) {
            write_raw("err: bad topic\r\n");
            return;
        }

        payload_start_index = 3;
    } else if (msg.bus == BOARD_BUS_I2C) {
        if (argc < 4) {
            write_raw("usage: frame i2c1|i2c2 <addr7> <topic> <bytes...>\r\n");
            return;
        }

        if (parse_u8(argv[2], &msg.i2c_addr) == 0U) {
            write_raw("err: bad i2c addr\r\n");
            return;
        }

        if (parse_u8(argv[3], &topic) == 0U) {
            write_raw("err: bad topic\r\n");
            return;
        }

        payload_start_index = 4;
    } else {
        write_raw("err: unsupported bus\r\n");
        return;
    }

    msg.topic = (topic_id_t)topic;

    if (parse_payload(argc, argv, payload_start_index, &msg) == 0U) {
        return;
    }

    (void)message_manager_publish(TOPIC_TRANSPORT_FRAME, &msg, sizeof(msg));
    publish_pc_command(TOPIC_TRANSPORT_FRAME, argc, argv);
}

static void handle_frame_rx(int argc, char **argv)
{
    board_bus_t bus;
    uint8_t instance;
    uint8_t i2c_addr = 0;
    uint8_t len;
    int len_index;

    if (argc < 3) {
        write_raw("usage: framerx spi1|spi2 <len>\r\n");
        write_raw("       framerx i2c1|i2c2 <addr7> <len>\r\n");
        return;
    }

    if (parse_bus(argv[1], &bus, &instance) == 0U) {
        write_raw("err: unknown bus\r\n");
        return;
    }

    if (bus == BOARD_BUS_SPI) {
        len_index = 2;
    } else if (bus == BOARD_BUS_I2C) {
        if (argc < 4) {
            write_raw("usage: framerx i2c1|i2c2 <addr7> <len>\r\n");
            return;
        }

        if (parse_u8(argv[2], &i2c_addr) == 0U) {
            write_raw("err: bad i2c addr\r\n");
            return;
        }

        len_index = 3;
    } else {
        write_raw("err: uart1 receives frames automatically\r\n");
        return;
    }

    if (parse_u8(argv[len_index], &len) == 0U) {
        write_raw("err: bad len\r\n");
        return;
    }

    if (device_manager_receive_frame(bus, instance, i2c_addr, len) != 0U) {
        write_raw("rx read ok\r\n");
    } else {
        write_raw("rx read err\r\n");
    }
}

static uint8_t parse_request_payload(int argc, char **argv, int start_index, bus_request_msg_t *msg)
{
    int i;
    uint8_t value;

    msg->request_len = 0;

    for (i = start_index; i < argc; i++) {
        if (msg->request_len >= BUS_REQUEST_PAYLOAD_MAX_LEN) {
            write_raw("err: request payload too long\r\n");
            return 0;
        }

        if (parse_u8(argv[i], &value) == 0U) {
            write_raw("err: request byte must be 0..255 or 0x00..0xFF\r\n");
            return 0;
        }

        msg->request_payload[msg->request_len++] = value;
    }

    return 1;
}

static void handle_request(int argc, char **argv)
{
    bus_request_msg_t msg;
    board_bus_t bus;
    int topic_index;
    int response_len_index;
    int payload_index;

    if (argc < 4) {
        write_raw("usage: request uart1 <topic> <response_len> <args...>\r\n");
        write_raw("       request spi1|spi2 <topic> <response_len> <args...>\r\n");
        write_raw("       request i2c1|i2c2 <addr7> <topic> <response_len> <args...>\r\n");
        return;
    }

    memset(&msg, 0, sizeof(msg));

    if (parse_bus(argv[1], &bus, &msg.instance) == 0U) {
        write_raw("err: unknown bus\r\n");
        return;
    }

    msg.bus = (uint8_t)bus;

    if (msg.bus == BOARD_BUS_I2C) {
        if (argc < 5) {
            write_raw("usage: request i2c1|i2c2 <addr7> <topic> <response_len> <args...>\r\n");
            return;
        }

        if (parse_u8(argv[2], &msg.i2c_addr) == 0U) {
            write_raw("err: bad i2c addr\r\n");
            return;
        }

        topic_index = 3;
        response_len_index = 4;
        payload_index = 5;
    } else if ((msg.bus == BOARD_BUS_UART) || (msg.bus == BOARD_BUS_SPI)) {
        topic_index = 2;
        response_len_index = 3;
        payload_index = 4;
    } else {
        write_raw("err: unsupported bus\r\n");
        return;
    }

    if (parse_u8(argv[topic_index], &msg.request_topic) == 0U) {
        write_raw("err: bad topic\r\n");
        return;
    }

    if (parse_u8(argv[response_len_index], &msg.response_len) == 0U) {
        write_raw("err: bad response_len\r\n");
        return;
    }

    if (parse_request_payload(argc, argv, payload_index, &msg) == 0U) {
        return;
    }

    (void)message_manager_publish(TOPIC_BUS_REQUEST, &msg, sizeof(msg));
    publish_pc_command(TOPIC_BUS_REQUEST, argc, argv);
}

static void handle_led_request(int argc, char **argv)
{
    bus_request_msg_t msg;
    board_bus_t bus;

    if (argc < 2) {
        write_raw("usage: ledreq uart1|spi1|spi2\r\n");
        write_raw("       ledreq i2c1|i2c2 <addr7>\r\n");
        return;
    }

    memset(&msg, 0, sizeof(msg));

    if (parse_bus(argv[1], &bus, &msg.instance) == 0U) {
        write_raw("err: unknown bus\r\n");
        return;
    }

    msg.bus = (uint8_t)bus;

    if (msg.bus == BOARD_BUS_I2C) {
        if (argc < 3) {
            write_raw("usage: ledreq i2c1|i2c2 <addr7>\r\n");
            return;
        }

        if (parse_u8(argv[2], &msg.i2c_addr) == 0U) {
            write_raw("err: bad i2c addr\r\n");
            return;
        }
    }

    msg.request_topic = TOPIC_LED_STATUS;
    msg.response_len = 11U;
    msg.request_len = 0U;

    (void)message_manager_publish(TOPIC_BUS_REQUEST, &msg, sizeof(msg));
    publish_pc_command(TOPIC_BUS_REQUEST, argc, argv);
}

static void handle_led_tx(int argc, char **argv)
{
    transport_frame_msg_t msg;
    led_control_msg_t led;
    board_bus_t bus;
    int command_index;

    if (argc < 4) {
        write_raw("usage: ledtx uart1|spi1|spi2 blink <hz> <count>\r\n");
        write_raw("       ledtx i2c1|i2c2 <addr7> blink <hz> <count>\r\n");
        return;
    }

    memset(&msg, 0, sizeof(msg));
    memset(&led, 0, sizeof(led));

    if (parse_bus(argv[1], &bus, &msg.instance) == 0U) {
        write_raw("err: unknown bus\r\n");
        return;
    }

    msg.bus = (uint8_t)bus;

    if (msg.bus == BOARD_BUS_I2C) {
        if (argc < 5) {
            write_raw("usage: ledtx i2c1|i2c2 <addr7> blink <hz> <count>\r\n");
            return;
        }

        if (parse_u8(argv[2], &msg.i2c_addr) == 0U) {
            write_raw("err: bad i2c addr\r\n");
            return;
        }

        command_index = 3;
    } else {
        command_index = 2;
    }

    if (streq(argv[command_index], "blink") == 0U) {
        write_raw("err: ledtx supports blink\r\n");
        return;
    }

    led.led_id = 0;
    led.command = LED_CMD_BLINK_HZ_COUNT;
    led.hz = 1U;
    led.count = 0U;

    if ((argc > (command_index + 1)) && (parse_u16(argv[command_index + 1], &led.hz) == 0U)) {
        write_raw("err: bad hz\r\n");
        return;
    }

    if ((argc > (command_index + 2)) && (parse_u16(argv[command_index + 2], &led.count) == 0U)) {
        write_raw("err: bad count\r\n");
        return;
    }

    msg.topic = TOPIC_LED_CONTROL;
    msg.len = LED_CONTROL_MSG_SIZE;
    encode_led_payload(&led, msg.payload);

    (void)message_manager_publish(TOPIC_TRANSPORT_FRAME, &msg, sizeof(msg));
    publish_pc_command(TOPIC_TRANSPORT_FRAME, argc, argv);
}

static void handle_gps(int argc, char **argv)
{
    gps_app_status_t status;

    if ((argc < 2) || (streq(argv[1], "status") == 0U)) {
        write_raw("usage: gps status\r\n");
        return;
    }

    gps_app_get_status(&status);
    write_raw("gps rx_bytes ");
    write_u32(status.rx_bytes);
    write_raw("\r\nsentences ");
    write_u32(status.sentences);
    write_raw("\r\nfix_valid ");
    write_u32(status.fix_valid);
    write_raw("\r\nposition_valid ");
    write_u32(status.position_valid);
    write_raw("\r\nfix_quality ");
    write_u32(status.fix_quality);
    write_raw("\r\nfix_type ");
    write_u32(status.fix_type);
    write_raw("\r\nrmc_status ");
    write_char_or_dash(status.rmc_status);
    write_raw("\r\nmode ");
    write_char_or_dash(status.mode);
    write_raw("\r\nsatellites_used ");
    write_u32(status.satellites);
    write_raw("\r\nsatellites_view ");
    write_u32(status.satellites_in_view);
    write_raw("\r\nutc_time ");
    write_field_or_dash(status.utc_time);
    write_raw("\r\ndate ");
    write_field_or_dash(status.date);
    write_raw("\r\nlatitude ");
    if (status.position_valid != 0U) {
        write_fixed_e7(status.latitude_e7);
    } else {
        write_raw("-");
    }
    write_raw("\r\nlongitude ");
    if (status.position_valid != 0U) {
        write_fixed_e7(status.longitude_e7);
    } else {
        write_raw("-");
    }
    write_raw("\r\nlat_raw ");
    write_field_or_dash(status.latitude_raw);
    write_raw(" ");
    write_char_or_dash(status.ns);
    write_raw("\r\nlon_raw ");
    write_field_or_dash(status.longitude_raw);
    write_raw(" ");
    write_char_or_dash(status.ew);
    write_raw("\r\nspeed_knots ");
    write_field_or_dash(status.speed_knots);
    write_raw("\r\ncourse_deg ");
    write_field_or_dash(status.course_deg);
    write_raw("\r\nhdop ");
    write_field_or_dash(status.hdop);
    write_raw("\r\naltitude_m ");
    write_field_or_dash(status.altitude_m);
    write_raw("\r\noverflow ");
    write_u32(status.overflow_count);
    write_raw("\r\nparse_errors ");
    write_u32(status.parse_errors);
    write_raw("\r\nlast ");
    write_raw(status.last_sentence);
    write_raw("\r\n");
}

static void handle_status(void)
{
    (void)message_manager_publish(TOPIC_LINK_STATUS, &g_link_status, sizeof(g_link_status));
    write_raw("status: link up\r\n");
}

static void handle_param(int argc, char **argv)
{
    int32_t value;
    param_id_t id;

    if (argc < 2) {
        write_raw("usage: param show|get|set\r\n");
        return;
    }

    if (streq(argv[1], "show") != 0U) {
        for (id = 0; id < PARAM_COUNT; id++) {
            write_raw(param_name(id));
            write_raw(" ");
            write_i32(param_get(id));
            write_raw("\r\n");
        }
        return;
    }

    if (streq(argv[1], "get") != 0U) {
        if (argc < 3) {
            write_raw("usage: param get <name>\r\n");
            return;
        }

        if (param_get_by_name(argv[2], &value) == 0U) {
            write_raw("err: param not found\r\n");
            return;
        }

        write_raw(argv[2]);
        write_raw(" ");
        write_i32(value);
        write_raw("\r\n");
        return;
    }

    if (streq(argv[1], "set") != 0U) {
        if (argc < 4) {
            write_raw("usage: param set <name> <value>\r\n");
            return;
        }

        if (parse_i32(argv[3], &value) == 0U) {
            write_raw("err: bad value\r\n");
            return;
        }

        if (param_set_by_name(argv[2], value) == 0U) {
            write_raw("err: param set failed\r\n");
            return;
        }

        write_raw("ok\r\n");
        return;
    }

    write_raw("err: unknown param command\r\n");
}

static void handle_help(void)
{
    write_raw("commands:\r\n");
    write_raw("\r\nlocal led:\r\n");
    write_raw("  led on\r\n");
    write_raw("  led off\r\n");
    write_raw("  led toggle\r\n");
    write_raw("  led blink <hz> <count>     ex: led blink 2 5\r\n");
    write_raw("\r\nsend led frame to slave:\r\n");
    write_raw("  ledtx uart1 blink <hz> <count>\r\n");
    write_raw("  ledtx spi1|spi2 blink <hz> <count>\r\n");
    write_raw("  ledtx i2c1|i2c2 <addr7> blink <hz> <count>\r\n");
    write_raw("  ex: ledtx uart1 blink 2 5\r\n");
    write_raw("\r\nrequest led status from slave:\r\n");
    write_raw("  ledreq uart1\r\n");
    write_raw("  ledreq spi1|spi2\r\n");
    write_raw("  ledreq i2c1|i2c2 <addr7>  ex: ledreq i2c1 0x42\r\n");
    write_raw("\r\nboard config:\r\n");
    write_raw("  board i2c1|i2c2 enable|disable\r\n");
    write_raw("  board spi1|spi2 enable|disable\r\n");
    write_raw("  board uart1 enable|disable\r\n");
    write_raw("\r\nuart1 protocol:\r\n");
    write_raw("  uart1 protocol              show current protocol\r\n");
    write_raw("  uart1 protocol 0|slave      slave control protocol\r\n");
    write_raw("  uart1 protocol 1|gps        GPS BN-220 NMEA input\r\n");
    write_raw("  uart1 status\r\n");
    write_raw("  gps status\r\n");
    write_raw("\r\nrequest generic topic:\r\n");
    write_raw("  request uart1 <topic> <response_len> <args...>\r\n");
    write_raw("  request spi1|spi2 <topic> <response_len> <args...>\r\n");
    write_raw("  request i2c1|i2c2 <addr7> <topic> <response_len> <args...>\r\n");
    write_raw("\r\nparameters:\r\n");
    write_raw("  param show\r\n");
    write_raw("  param get <name>\r\n");
    write_raw("  param set <name> <value>\r\n");
}

static void handle_line(char *line)
{
    char *argv[20];
    int argc = 0;
    char *token = strtok(line, " \t");

    while ((token != 0) && (argc < 20)) {
        argv[argc++] = token;
        token = strtok(0, " \t");
    }

    if (argc == 0) {
        return;
    }

    if (streq(argv[0], "help") != 0U) {
        handle_help();
    } else if (streq(argv[0], "led") != 0U) {
        handle_led(argc, argv);
    } else if (streq(argv[0], "board") != 0U) {
        handle_board(argc, argv);
    } else if (streq(argv[0], "uart1") != 0U) {
        handle_uart1(argc, argv);
    } else if (streq(argv[0], "topic") != 0U) {
        handle_topic(argc, argv);
    } else if ((streq(argv[0], "frame") != 0U) || (streq(argv[0], "send") != 0U)) {
        handle_frame(argc, argv);
    } else if ((streq(argv[0], "framerx") != 0U) || (streq(argv[0], "recv") != 0U)) {
        handle_frame_rx(argc, argv);
    } else if ((streq(argv[0], "request") != 0U) || (streq(argv[0], "req") != 0U)) {
        handle_request(argc, argv);
    } else if ((streq(argv[0], "ledreq") != 0U) || (streq(argv[0], "ledstatus") != 0U)) {
        handle_led_request(argc, argv);
    } else if ((streq(argv[0], "ledtx") != 0U) || (streq(argv[0], "ledsend") != 0U)) {
        handle_led_tx(argc, argv);
    } else if (streq(argv[0], "param") != 0U) {
        handle_param(argc, argv);
    } else if (streq(argv[0], "gps") != 0U) {
        handle_gps(argc, argv);
    } else if (streq(argv[0], "status") != 0U) {
        handle_status();
    } else {
        write_raw("err: unknown command\r\n");
    }
}

static uint8_t count_line_args(const char *line, char *copy, uint8_t copy_size, char **argv, uint8_t max_args)
{
    uint8_t argc = 0;
    char *token;

    if ((line == 0) || (copy == 0) || (argv == 0) || (copy_size == 0U)) {
        return 0;
    }

    strncpy(copy, line, copy_size - 1U);
    copy[copy_size - 1U] = '\0';

    token = strtok(copy, " \t");

    while ((token != 0) && (argc < max_args)) {
        argv[argc++] = token;
        token = strtok(0, " \t");
    }

    return argc;
}

static uint8_t line_is_complete_command(const char *line)
{
    char copy[CLI_APP_LINE_SIZE];
    char *argv[20];
    uint8_t argc = count_line_args(line, copy, sizeof(copy), argv, 20);

    if (argc == 0U) {
        return 0;
    }

    if (streq(argv[0], "led") != 0U) {
        if ((argc >= 2U) &&
            ((streq(argv[1], "on") != 0U) || (streq(argv[1], "off") != 0U) ||
             (streq(argv[1], "toggle") != 0U))) {
            return 1;
        }

        return ((argc >= 4U) && (streq(argv[1], "blink") != 0U)) ? 1U : 0U;
    }

    if ((streq(argv[0], "ledtx") != 0U) || (streq(argv[0], "ledsend") != 0U)) {
        if (argc < 2U) {
            return 0;
        }

        if (strncmp(argv[1], "i2c", 3) == 0) {
            return (argc >= 6U) ? 1U : 0U;
        }

        return (argc >= 5U) ? 1U : 0U;
    }

    if ((streq(argv[0], "request") != 0U) || (streq(argv[0], "req") != 0U)) {
        if (argc < 2U) {
            return 0;
        }

        if (strncmp(argv[1], "i2c", 3) == 0) {
            return (argc >= 5U) ? 1U : 0U;
        }

        return (argc >= 4U) ? 1U : 0U;
    }

    if ((streq(argv[0], "ledreq") != 0U) || (streq(argv[0], "ledstatus") != 0U)) {
        if (argc < 2U) {
            return 0;
        }

        if (strncmp(argv[1], "i2c", 3) == 0) {
            return (argc >= 3U) ? 1U : 0U;
        }

        return (argc >= 2U) ? 1U : 0U;
    }

    if ((streq(argv[0], "framerx") != 0U) || (streq(argv[0], "recv") != 0U)) {
        if (argc < 2U) {
            return 0;
        }

        if (strncmp(argv[1], "i2c", 3) == 0) {
            return (argc >= 4U) ? 1U : 0U;
        }

        return (argc >= 3U) ? 1U : 0U;
    }

    if (streq(argv[0], "param") != 0U) {
        if (argc < 2U) {
            return 0;
        }

        if (streq(argv[1], "show") != 0U) {
            return 1;
        }

        if (streq(argv[1], "get") != 0U) {
            return (argc >= 3U) ? 1U : 0U;
        }

        if (streq(argv[1], "set") != 0U) {
            return (argc >= 4U) ? 1U : 0U;
        }
    }

    if (streq(argv[0], "uart1") != 0U) {
        if (argc < 2U) {
            return 0;
        }

        if (streq(argv[1], "status") != 0U) {
            return 1;
        }

        if (streq(argv[1], "protocol") != 0U) {
            return (argc >= 3U) ? 1U : 0U;
        }
    }

    if (streq(argv[0], "gps") != 0U) {
        return ((argc >= 2U) && (streq(argv[1], "status") != 0U)) ? 1U : 0U;
    }

    return 0;
}

static void execute_current_line(void)
{
    if (g_line_len == 0U) {
        return;
    }

    g_line[g_line_len] = '\0';
    g_link_status.rx_lines++;
    write_raw("\r\n");
    handle_line(g_line);
    g_line_len = 0;
    write_raw("> ");
}

void cli_app_init(void)
{
    g_line_len = 0;
    g_last_byte_ms = system_time_port_get_ms();
    memset(&g_link_status, 0, sizeof(g_link_status));
    g_link_status.connected = 1;
    ringbuffer_init(&g_rx_buffer, g_rx_storage, sizeof(g_rx_storage));
    write_raw("\r\nstm32 px4-like commander ready\r\n> ");
}

void cli_app_rx_byte(uint8_t byte)
{
    g_link_status.rx_bytes++;
    g_link_status.last_rx_ms = system_time_port_get_ms();
    g_last_byte_ms = g_link_status.last_rx_ms;

    if (ringbuffer_push(&g_rx_buffer, byte) == 0U) {
        g_link_status.rx_errors++;
    }
}

void cli_app_update(void)
{
    uint8_t byte;

    while (ringbuffer_pop(&g_rx_buffer, &byte) != 0U) {
        if ((byte == '\r') || (byte == '\n') || (byte == '\0') || (byte == ';')) {
            if (g_line_len > 0U) {
                execute_current_line();
            }
        } else if ((byte == 0x08U) || (byte == 0x7FU)) {
            if (g_line_len > 0U) {
                g_line_len--;
                write_raw("\b \b");
            }
        } else if (g_line_len < (CLI_APP_LINE_SIZE - 1U)) {
            g_line[g_line_len++] = (char)byte;
        } else {
            g_line_len = 0;
            g_link_status.rx_errors++;
            write_raw("\r\nerr: line too long\r\n> ");
        }
    }

    if ((g_line_len > 0U) &&
        ((system_time_port_get_ms() - g_last_byte_ms) >= CLI_APP_AUTO_EXEC_MS)) {
        g_line[g_line_len] = '\0';

        if (line_is_complete_command(g_line) != 0U) {
            execute_current_line();
        }
    }
}
