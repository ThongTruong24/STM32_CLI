#ifndef STM32_SPI_DRIVER_H
#define STM32_SPI_DRIVER_H

#include <stdint.h>
#include "stm32f1xx_hal.h"

SPI_HandleTypeDef *stm32_spi_driver_get_handle(uint8_t instance);
uint8_t stm32_spi_driver_write(uint8_t instance, const uint8_t *data, uint8_t len,
                               uint32_t timeout_ms);
uint8_t stm32_spi_driver_read(uint8_t instance, uint8_t *data, uint8_t len,
                              uint32_t timeout_ms);
uint8_t stm32_spi_driver_transfer(uint8_t instance, const uint8_t *tx, uint8_t *rx,
                                  uint8_t len, uint32_t timeout_ms);
uint8_t stm32_spi_driver_is_slave(uint8_t instance);
uint8_t stm32_spi_driver_start_slave_transfer_it(uint8_t instance, uint8_t *tx,
                                                 uint8_t *rx, uint8_t len);
uint8_t stm32_spi_driver_abort_it(uint8_t instance);
uint8_t stm32_spi_driver_init(uint8_t instance);
uint8_t stm32_spi_driver_deinit(uint8_t instance);

#endif
