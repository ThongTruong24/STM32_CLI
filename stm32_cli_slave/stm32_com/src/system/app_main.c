#include "app_main.h"
#include "main.h"
#include <stdio.h>
#include <string.h>
#include "protocol.h"
#include "led_control_msg.h"
#include "led_status_msg.h"

#define RX_BUFFER_SIZE 128U
#define SLAVE_DEBUG_TEXT_MAX_LEN 32U

extern UART_HandleTypeDef huart1;

static UART_HandleTypeDef *g_debug_uart;
static uint8_t g_uart1_rx_byte;
static uint8_t g_rx_buffer[RX_BUFFER_SIZE];
static volatile uint8_t g_rx_head;
static volatile uint8_t g_rx_tail;
static protocol_parser_t g_uart1_parser;

static uint8_t g_led_state;
static uint8_t g_blinking;
static uint16_t g_hz;
static uint16_t g_remaining;
static uint16_t g_toggle_period_ms;
static uint16_t g_remaining_toggles;
static uint32_t g_last_toggle_ms;
static uint8_t g_send_status_pending;

static void debug_write(const char *text)
{
    if ((g_debug_uart != 0) && (text != 0)) {
        (void)HAL_UART_Transmit(g_debug_uart, (uint8_t *)text, (uint16_t)strlen(text), 100);
    }
}

static void debug_print_bytes(const char *prefix, const uint8_t *data, uint8_t len)
{
    char line[24];
    uint8_t i;

    if ((prefix == 0) || (data == 0)) {
        return;
    }

    debug_write(prefix);

    for (i = 0; i < len; i++) {
        snprintf(line, sizeof(line), " %02X", data[i]);
        debug_write(line);
    }

    debug_write("\r\n");
}

static void debug_print_frame(const char *prefix, const protocol_frame_t *frame)
{
    char line[48];

    if ((prefix == 0) || (frame == 0)) {
        return;
    }

    snprintf(line, sizeof(line), "%s topic=%u len=%u",
             prefix, (unsigned int)frame->topic, (unsigned int)frame->len);
    debug_write(line);
    debug_print_bytes(" payload:", frame->payload, frame->len);
}

static void rx_push(uint8_t byte)
{
    uint8_t next = (uint8_t)((g_rx_head + 1U) % RX_BUFFER_SIZE);

    if (next != g_rx_tail) {
        g_rx_buffer[g_rx_head] = byte;
        g_rx_head = next;
    }
}

static uint8_t rx_pop(uint8_t *byte)
{
    if ((byte == 0) || (g_rx_tail == g_rx_head)) {
        return 0U;
    }

    *byte = g_rx_buffer[g_rx_tail];
    g_rx_tail = (uint8_t)((g_rx_tail + 1U) % RX_BUFFER_SIZE);
    return 1U;
}

static void led_apply(void)
{
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, (g_led_state == LED_STATE_ON) ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

static uint16_t hz_to_toggle_period_ms(uint16_t hz)
{
    uint32_t period;

    if (hz == 0U) {
        return 500U;
    }

    period = 1000UL / ((uint32_t)hz * 2UL);

    if (period == 0UL) {
        period = 1UL;
    }

    if (period > 65535UL) {
        period = 65535UL;
    }

    return (uint16_t)period;
}

static void send_protocol_frame(topic_id_t topic, const uint8_t *payload, uint8_t len)
{
    uint8_t frame[PROTOCOL_FRAME_MAX_LEN];
    uint8_t frame_len;

    frame_len = protocol_encode_frame(topic, payload, len, frame, sizeof(frame));

    if (frame_len == 0U) {
        debug_write("slave uart1 tx encode err\r\n");
        return;
    }

    debug_print_bytes("slave uart1 tx:", frame, frame_len);
    (void)HAL_UART_Transmit(&huart1, frame, frame_len, 100);
}

static void send_led_status(void)
{
    uint8_t payload[LED_STATUS_MSG_SIZE];

    payload[0] = 0U;
    payload[1] = g_led_state;
    payload[2] = g_blinking;
    payload[3] = 0U;
    payload[4] = (uint8_t)(g_hz & 0xFFU);
    payload[5] = (uint8_t)(g_hz >> 8);
    payload[6] = (uint8_t)(g_remaining & 0xFFU);
    payload[7] = (uint8_t)(g_remaining >> 8);

    send_protocol_frame(TOPIC_LED_STATUS, payload, LED_STATUS_MSG_SIZE);
}

static void send_text_response(topic_id_t topic, const char *text)
{
    uint8_t payload[SLAVE_DEBUG_TEXT_MAX_LEN];
    uint8_t len;

    if (text == 0) {
        return;
    }

    len = (uint8_t)strlen(text);

    if (len > sizeof(payload)) {
        len = sizeof(payload);
    }

    memcpy(payload, text, len);
    send_protocol_frame(topic, payload, len);
}

static void handle_led_control(const uint8_t *payload, uint8_t len)
{
    uint8_t cmd;
    uint16_t hz;
    uint16_t count;

    if ((payload == 0) || (len < 8U)) {
        return;
    }

    cmd = payload[1];
    hz = (uint16_t)payload[4] | ((uint16_t)payload[5] << 8);
    count = (uint16_t)payload[6] | ((uint16_t)payload[7] << 8);

    if (cmd == LED_CMD_ON) {
        g_blinking = 0U;
        g_led_state = LED_STATE_ON;
        g_hz = 0U;
        g_remaining = 0U;
        led_apply();
    } else if (cmd == LED_CMD_OFF) {
        g_blinking = 0U;
        g_led_state = LED_STATE_OFF;
        g_hz = 0U;
        g_remaining = 0U;
        led_apply();
    } else if (cmd == LED_CMD_TOGGLE) {
        g_blinking = 0U;
        g_led_state = (g_led_state == LED_STATE_ON) ? LED_STATE_OFF : LED_STATE_ON;
        g_hz = 0U;
        g_remaining = 0U;
        led_apply();
    } else if (cmd == LED_CMD_BLINK_HZ_COUNT) {
        g_blinking = 1U;
        g_led_state = LED_STATE_OFF;
        g_hz = hz;
        g_remaining = count;
        g_remaining_toggles = (count > 32767U) ? 65535U : (uint16_t)(count * 2U);
        g_toggle_period_ms = hz_to_toggle_period_ms(hz);
        g_last_toggle_ms = HAL_GetTick();
        led_apply();
    }
}

static void handle_data_request(const protocol_frame_t *frame)
{
    topic_id_t requested_topic;
    char text[SLAVE_DEBUG_TEXT_MAX_LEN];

    if ((frame == 0) || (frame->len < 3U)) {
        return;
    }

    requested_topic = (topic_id_t)frame->payload[0];

    if (requested_topic == TOPIC_LED_STATUS) {
        g_send_status_pending = 1U;
    } else if (requested_topic < TOPIC_MAX) {
        snprintf(text, sizeof(text), "slave topic %u ok", (unsigned int)requested_topic);
        send_text_response(requested_topic, text);
    }
}

static void handle_frame(const protocol_frame_t *frame)
{
    char text[SLAVE_DEBUG_TEXT_MAX_LEN];

    if (frame == 0) {
        return;
    }

    debug_print_frame("slave frame rx", frame);

    if (frame->topic == TOPIC_LED_CONTROL) {
        handle_led_control(frame->payload, frame->len);
        g_send_status_pending = 1U;
    } else if (frame->topic == TOPIC_DATA_REQUEST) {
        handle_data_request(frame);
    } else if (frame->topic < TOPIC_MAX) {
        snprintf(text, sizeof(text), "slave rx topic %u", (unsigned int)frame->topic);
        send_text_response(frame->topic, text);
    }
}

static void parse_uart1_byte(uint8_t byte)
{
    protocol_frame_t frame;
    char line[24];

    snprintf(line, sizeof(line), "slave uart1 rx %02X\r\n", byte);
    debug_write(line);

    if (protocol_parse_byte(&g_uart1_parser, byte, &frame) != 0U) {
        handle_frame(&frame);
    }
}

static void process_uart1_rx(void)
{
    uint8_t byte;

    while (rx_pop(&byte) != 0U) {
        parse_uart1_byte(byte);
    }
}

static void update_blink(void)
{
    if ((g_blinking == 0U) || ((HAL_GetTick() - g_last_toggle_ms) < g_toggle_period_ms)) {
        return;
    }

    g_last_toggle_ms = HAL_GetTick();
    g_led_state = (g_led_state == LED_STATE_ON) ? LED_STATE_OFF : LED_STATE_ON;
    led_apply();

    if (g_remaining_toggles > 0U) {
        g_remaining_toggles--;
        g_remaining = (uint16_t)((g_remaining_toggles + 1U) / 2U);

        if (g_remaining_toggles == 0U) {
            g_blinking = 0U;
            g_led_state = LED_STATE_OFF;
            g_hz = 0U;
            led_apply();
        }
    }
}

void app_main_init(UART_HandleTypeDef *debug_uart)
{
    g_debug_uart = debug_uart;

    g_rx_head = 0U;
    g_rx_tail = 0U;
    protocol_parser_init(&g_uart1_parser);
    g_led_state = LED_STATE_OFF;
    g_blinking = 0U;
    g_hz = 0U;
    g_remaining = 0U;
    g_remaining_toggles = 0U;
    g_toggle_period_ms = 500U;
    g_last_toggle_ms = HAL_GetTick();
    g_send_status_pending = 0U;
    led_apply();
    debug_write("\r\nslave uart bridge ready\r\n");
    (void)HAL_UART_Receive_IT(&huart1, &g_uart1_rx_byte, 1);
}

void app_main_loop(void)
{
    process_uart1_rx();
    update_blink();

    if (g_send_status_pending != 0U) {
        g_send_status_pending = 0U;
        send_led_status();
    }
}

void app_uart_rx_complete(UART_HandleTypeDef *huart)
{
    if ((huart != 0) && (huart->Instance == USART1)) {
        rx_push(g_uart1_rx_byte);
        (void)HAL_UART_Receive_IT(&huart1, &g_uart1_rx_byte, 1);
    }
}

void app_uart_error(UART_HandleTypeDef *huart)
{
    if ((huart != 0) && (huart->Instance == USART1)) {
        (void)HAL_UART_Receive_IT(&huart1, &g_uart1_rx_byte, 1);
    }
}
