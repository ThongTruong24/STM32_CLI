#ifndef DEVICE_MANAGER_H
#define DEVICE_MANAGER_H

#include <stdint.h>
#include "board_config_msg.h"
#include "topic_id.h"

void device_manager_init(void);
void device_manager_update(void);
uint8_t device_manager_handle_event(topic_id_t topic, const void *data, uint8_t size);
void device_manager_rx_byte(board_bus_t bus, uint8_t instance, uint8_t byte);
void device_manager_rx_bytes(board_bus_t bus, uint8_t instance, const uint8_t *data, uint8_t len);
uint8_t device_manager_receive_frame(board_bus_t bus, uint8_t instance, uint8_t i2c_addr, uint8_t len);
void device_manager_slave_start(void);
void device_manager_spi_txrx_complete(uint8_t instance);
void device_manager_i2c_rx_complete(uint8_t instance);
void device_manager_i2c_tx_complete(uint8_t instance);
void device_manager_bus_error(void);

#endif
