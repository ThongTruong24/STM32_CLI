#ifndef PROTOCOL_SERVICE_H
#define PROTOCOL_SERVICE_H

#include <stdint.h>
#include "board_config_msg.h"

void protocol_service_init(void);
void protocol_service_reset_bus(board_bus_t bus, uint8_t instance);
void protocol_service_feed_byte(board_bus_t bus, uint8_t instance, uint8_t byte);
void protocol_service_feed_bytes(board_bus_t bus, uint8_t instance, const uint8_t *data,
                                 uint8_t len);

#endif
