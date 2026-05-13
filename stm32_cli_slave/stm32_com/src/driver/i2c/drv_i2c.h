#ifndef DRV_I2C_H
#define DRV_I2C_H

#include <stdint.h>

uint8_t drv_i2c_is_enabled(uint8_t instance);
uint8_t drv_i2c_master_write(uint8_t instance, uint8_t addr7, const uint8_t *data, uint8_t len,
                             uint32_t timeout_ms);
uint8_t drv_i2c_master_read(uint8_t instance, uint8_t addr7, uint8_t *data, uint8_t len,
                            uint32_t timeout_ms);
uint8_t drv_i2c_slave_write(uint8_t instance, const uint8_t *data, uint8_t len,
                            uint32_t timeout_ms);

#endif
