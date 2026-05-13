#ifndef TRANSPORT_FRAME_MSG_H
#define TRANSPORT_FRAME_MSG_H

#include <stdint.h>
#include "board_config_msg.h"
#include "topic_id.h"

#define TRANSPORT_PAYLOAD_MAX_LEN 64

typedef struct {
    uint8_t bus;
    uint8_t instance;
    uint8_t i2c_addr;
    uint8_t topic;
    uint8_t len;
    uint8_t payload[TRANSPORT_PAYLOAD_MAX_LEN];
} transport_frame_msg_t;

typedef char transport_frame_msg_size_check[(sizeof(transport_frame_msg_t) <= TOPIC_MSG_MAX_SIZE) ? 1 : -1];

#endif
