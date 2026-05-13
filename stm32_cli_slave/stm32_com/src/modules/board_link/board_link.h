#ifndef BOARD_LINK_H
#define BOARD_LINK_H

#include <stdint.h>
#include "board_config_msg.h"

void board_link_init(void);
void board_link_update(void);
void board_link_rx_byte(board_bus_t bus, uint8_t instance, uint8_t byte);
void board_link_rx_bytes(board_bus_t bus, uint8_t instance, const uint8_t *data, uint8_t len);
uint8_t board_link_receive_frame(board_bus_t bus, uint8_t instance, uint8_t i2c_addr, uint8_t len);

#endif
