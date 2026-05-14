#ifndef TRANSPORT_MANAGER_H
#define TRANSPORT_MANAGER_H

#include <stdint.h>
#include "board_config_msg.h"
#include "bus_request_msg.h"
#include "topic_id.h"
#include "transport_frame_msg.h"

uint8_t transport_manager_bus_enabled(board_bus_t bus, uint8_t instance);
uint8_t transport_manager_send_frame(const transport_frame_msg_t *msg);
void transport_manager_send_response_frame(board_bus_t bus, uint8_t instance, topic_id_t topic,
                                           const uint8_t *payload, uint8_t len);
uint8_t transport_manager_send_request_frame(const bus_request_msg_t *request,
                                             const uint8_t *tx_frame, uint8_t tx_len);

#endif
