#ifndef BUS_REQUEST_MSG_H
#define BUS_REQUEST_MSG_H

#include <stdint.h>
#include "board_config_msg.h"
#include "topic_id.h"

#define BUS_REQUEST_PAYLOAD_MAX_LEN 32

typedef struct {
    uint8_t bus;
    uint8_t instance;
    uint8_t i2c_addr;
    uint8_t request_topic;
    uint8_t response_len;
    uint8_t request_len;
    uint8_t request_payload[BUS_REQUEST_PAYLOAD_MAX_LEN];
} bus_request_msg_t;

typedef char bus_request_msg_size_check[(sizeof(bus_request_msg_t) <= TOPIC_MSG_MAX_SIZE) ? 1 : -1];

#endif
