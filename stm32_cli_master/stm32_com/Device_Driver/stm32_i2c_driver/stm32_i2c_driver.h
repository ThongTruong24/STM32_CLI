#ifndef STM32_I2C_DRIVER_H
#define STM32_I2C_DRIVER_H

#include <stdint.h>
#include "stm32f1xx_hal.h"

I2C_HandleTypeDef *stm32_i2c_driver_get_handle(uint8_t instance);
uint8_t stm32_i2c_driver_master_write(uint8_t instance, uint8_t addr7,
                                      const uint8_t *data, uint8_t len,
                                      uint32_t timeout_ms);
uint8_t stm32_i2c_driver_master_read(uint8_t instance, uint8_t addr7, uint8_t *data,
                                     uint8_t len, uint32_t timeout_ms);
uint8_t stm32_i2c_driver_slave_write(uint8_t instance, const uint8_t *data, uint8_t len,
                                     uint32_t timeout_ms);
uint8_t stm32_i2c_driver_start_slave_receive_it(uint8_t instance, uint8_t *data, uint8_t len);
uint8_t stm32_i2c_driver_start_slave_transmit_it(uint8_t instance, uint8_t *data, uint8_t len);
uint8_t stm32_i2c_driver_init(uint8_t instance);
uint8_t stm32_i2c_driver_deinit(uint8_t instance);

#endif
