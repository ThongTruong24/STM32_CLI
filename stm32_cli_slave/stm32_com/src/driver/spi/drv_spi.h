#ifndef DRV_SPI_H
#define DRV_SPI_H

#include <stdint.h>

uint8_t drv_spi_is_enabled(uint8_t instance);
uint8_t drv_spi_write(uint8_t instance, const uint8_t *data, uint8_t len, uint32_t timeout_ms);
uint8_t drv_spi_read(uint8_t instance, uint8_t *data, uint8_t len, uint32_t timeout_ms);
uint8_t drv_spi_transfer(uint8_t instance, const uint8_t *tx, uint8_t *rx, uint8_t len,
                         uint32_t timeout_ms);

#endif
