#ifndef BOARD_CONFIG_MSG_H
#define BOARD_CONFIG_MSG_H

#include <stdint.h>

typedef enum {
    BOARD_BUS_I2C = 0,
    BOARD_BUS_SPI,
    BOARD_BUS_UART
} board_bus_t;

typedef enum {
    BOARD_CONFIG_DISABLE = 0,
    BOARD_CONFIG_ENABLE
} board_config_action_t;

typedef struct {
    board_bus_t bus;
    uint8_t instance;
    board_config_action_t action;
} board_config_msg_t;

#endif
