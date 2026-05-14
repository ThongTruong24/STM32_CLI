#include "request_service.h"
#include <string.h>
#include "device_log.h"
#include "message_manager.h"
#include "param.h"
#include "system_time_port.h"
#include "transport_manager.h"

static uint8_t g_uart_request_pending;
static topic_id_t g_uart_request_topic;
static uint32_t g_uart_request_start_ms;

uint32_t request_service_timeout_ms(void)
{
    return (uint32_t)param_get(PARAM_PROTO_TIMEOUT_MS);
}

void request_service_init(void)
{
    g_uart_request_pending = 0;
    g_uart_request_topic = TOPIC_MAX;
    g_uart_request_start_ms = 0;
}

void request_service_encode_led_status_payload(const led_status_msg_t *status, uint8_t *payload)
{
    if ((status == 0) || (payload == 0)) {
        return;
    }

    payload[0] = status->led_id;
    payload[1] = status->state;
    payload[2] = status->blinking;
    payload[3] = status->reserved;
    payload[4] = (uint8_t)(status->hz & 0xFFU);
    payload[5] = (uint8_t)(status->hz >> 8);
    payload[6] = (uint8_t)(status->remaining_count & 0xFFU);
    payload[7] = (uint8_t)(status->remaining_count >> 8);
}

void request_service_print_led_status(const uint8_t *payload, uint8_t len)
{
    uint16_t hz;
    uint16_t remaining;

    if ((payload == 0) || (len < LED_STATUS_MSG_SIZE)) {
        return;
    }

    hz = (uint16_t)payload[4] | ((uint16_t)payload[5] << 8);
    remaining = (uint16_t)payload[6] | ((uint16_t)payload[7] << 8);

    device_log_write("led status: ");
    device_log_write((payload[1] == LED_STATE_ON) ? "on" : "off");
    device_log_write(" blinking=");
    device_log_u32(payload[2]);
    device_log_write(" hz=");
    device_log_u32(hz);
    device_log_write(" remaining=");
    device_log_u32(remaining);
    device_log_write("\r\n");
}

void request_service_handle_data_request(board_bus_t bus, uint8_t instance,
                                         const protocol_frame_t *frame)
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
            request_service_encode_led_status_payload(&led_status, payload);
            transport_manager_send_response_frame(bus, instance, TOPIC_LED_STATUS, payload,
                                                  LED_STATUS_MSG_SIZE);
        }
    }
}

static uint8_t build_request_payload(const bus_request_msg_t *request, uint8_t *payload,
                                     uint8_t *len)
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

uint8_t request_service_process_bus_request(const bus_request_msg_t *request)
{
    uint8_t payload[BUS_REQUEST_PAYLOAD_MAX_LEN + 3U];
    uint8_t tx_frame[PROTOCOL_FRAME_MAX_LEN];
    uint8_t payload_len;
    uint8_t tx_len;
    uint8_t ok;

    if ((request == 0) || (request->response_len > PROTOCOL_FRAME_MAX_LEN)) {
        return 0;
    }

    if (transport_manager_bus_enabled((board_bus_t)request->bus, request->instance) == 0U) {
        device_log_write("request blocked: bus disabled\r\n");
        return 0;
    }

    memset(tx_frame, 0, sizeof(tx_frame));

    if (build_request_payload(request, payload, &payload_len) == 0U) {
        return 0;
    }

    tx_len = protocol_encode_frame(TOPIC_DATA_REQUEST, payload, payload_len, tx_frame,
                                   sizeof(tx_frame));

    if (tx_len == 0U) {
        return 0;
    }

    ok = transport_manager_send_request_frame(request, tx_frame, tx_len);

    if ((ok != 0U) && (request->bus == BOARD_BUS_UART)) {
        g_uart_request_pending = 1;
        g_uart_request_topic = (topic_id_t)request->request_topic;
        g_uart_request_start_ms = system_time_port_get_ms();
    }

    return ok;
}

void request_service_match_uart_response(topic_id_t topic)
{
    if ((g_uart_request_pending != 0U) && (topic == g_uart_request_topic)) {
        g_uart_request_pending = 0;
    }
}

void request_service_update(void)
{
    if ((g_uart_request_pending != 0U) &&
        ((system_time_port_get_ms() - g_uart_request_start_ms) >= request_service_timeout_ms())) {
        g_uart_request_pending = 0;
        device_log_write("request timeout: no uart response\r\n");
    }
}
