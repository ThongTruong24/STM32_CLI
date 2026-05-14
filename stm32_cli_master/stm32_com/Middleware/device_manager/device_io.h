#ifndef DEVICE_IO_H
#define DEVICE_IO_H

#include <stdint.h>
#include "board_config_msg.h"

void device_io_init(void);
void device_io_update(void);
void device_io_reset_bus(board_bus_t bus, uint8_t instance);
void device_io_rx_byte(board_bus_t bus, uint8_t instance, uint8_t byte);
void device_io_rx_bytes(board_bus_t bus, uint8_t instance, const uint8_t *data, uint8_t len);
uint8_t device_io_receive_frame(board_bus_t bus, uint8_t instance, uint8_t i2c_addr,
                                uint8_t len);
void device_io_slave_start(void);
void device_io_spi_txrx_complete(uint8_t instance);
void device_io_i2c_rx_complete(uint8_t instance);
void device_io_i2c_tx_complete(uint8_t instance);
void device_io_bus_error(void);
void device_io_set_slave_response_frame(board_bus_t bus, uint8_t instance,
                                        const uint8_t *frame, uint8_t frame_len,
                                        uint8_t start_i2c_tx);

#endif
