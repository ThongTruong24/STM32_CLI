#ifndef LINK_STATUS_MSG_H
#define LINK_STATUS_MSG_H

#include <stdint.h>

typedef struct {
    uint32_t rx_bytes;
    uint32_t rx_lines;
    uint32_t rx_errors;
    uint32_t last_rx_ms;
    uint8_t connected;
} link_status_msg_t;

#endif
