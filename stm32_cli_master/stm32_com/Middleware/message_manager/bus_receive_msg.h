#ifndef BUS_RECEIVE_MSG_H
#define BUS_RECEIVE_MSG_H

#include <stdint.h>
#include "board_config_msg.h"
#include "topic_id.h"

typedef struct {
    uint8_t bus;
    uint8_t instance;
    uint8_t i2c_addr;
    uint8_t len;
} bus_receive_msg_t;

typedef char bus_receive_msg_size_check[(sizeof(bus_receive_msg_t) <= TOPIC_MSG_MAX_SIZE) ? 1 : -1];

#endif
