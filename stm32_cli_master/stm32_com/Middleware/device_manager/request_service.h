#ifndef REQUEST_SERVICE_H
#define REQUEST_SERVICE_H

#include <stdint.h>
#include "board_config_msg.h"
#include "bus_request_msg.h"
#include "led_status_msg.h"
#include "protocol.h"
#include "topic_id.h"

void request_service_init(void);
void request_service_update(void);
uint32_t request_service_timeout_ms(void);
uint8_t request_service_process_bus_request(const bus_request_msg_t *request);
void request_service_handle_data_request(board_bus_t bus, uint8_t instance,
                                         const protocol_frame_t *frame);
void request_service_match_uart_response(topic_id_t topic);
void request_service_encode_led_status_payload(const led_status_msg_t *status, uint8_t *payload);
void request_service_print_led_status(const uint8_t *payload, uint8_t len);

#endif
