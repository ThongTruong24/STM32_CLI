#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include <stdint.h>
#include "board_config_msg.h"

uint8_t board_config_apply(const board_config_msg_t *msg);
const char *board_config_bus_name(board_bus_t bus);

#endif
