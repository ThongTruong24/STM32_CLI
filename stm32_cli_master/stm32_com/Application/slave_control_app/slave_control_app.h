#ifndef SLAVE_CONTROL_APP_H
#define SLAVE_CONTROL_APP_H

#include <stdint.h>

void slave_control_app_init(void);
void slave_control_app_loop(void);
void slave_control_app_cli_rx_byte(uint8_t byte);
uint8_t slave_control_app_bus_uart_rx_enabled(uint8_t instance);
void slave_control_app_bus_uart_rx_byte(uint8_t instance, uint8_t byte);
void slave_control_app_spi_txrx_complete(uint8_t instance);
void slave_control_app_i2c_rx_complete(uint8_t instance);
void slave_control_app_i2c_tx_complete(uint8_t instance);
void slave_control_app_bus_error(void);

#endif
