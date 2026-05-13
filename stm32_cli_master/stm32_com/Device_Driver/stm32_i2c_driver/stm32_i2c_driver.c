#include "stm32_i2c_driver.h"
#include "main.h"

extern I2C_HandleTypeDef hi2c1;
extern I2C_HandleTypeDef hi2c2;

I2C_HandleTypeDef *stm32_i2c_driver_get_handle(uint8_t instance)
{
    if (instance == 1U) {
        return &hi2c1;
    }

    if (instance == 2U) {
        return &hi2c2;
    }

    return 0;
}

uint8_t stm32_i2c_driver_master_write(uint8_t instance, uint8_t addr7,
                                      const uint8_t *data, uint8_t len,
                                      uint32_t timeout_ms)
{
    I2C_HandleTypeDef *i2c = stm32_i2c_driver_get_handle(instance);

    if ((i2c == 0) || (data == 0) || (len == 0U)) {
        return 0;
    }

    return (HAL_I2C_Master_Transmit(i2c, (uint16_t)(addr7 << 1), (uint8_t *)data, len,
                                    timeout_ms) == HAL_OK) ? 1U : 0U;
}

uint8_t stm32_i2c_driver_master_read(uint8_t instance, uint8_t addr7, uint8_t *data,
                                     uint8_t len, uint32_t timeout_ms)
{
    I2C_HandleTypeDef *i2c = stm32_i2c_driver_get_handle(instance);

    if ((i2c == 0) || (data == 0) || (len == 0U)) {
        return 0;
    }

    return (HAL_I2C_Master_Receive(i2c, (uint16_t)(addr7 << 1), data, len,
                                   timeout_ms) == HAL_OK) ? 1U : 0U;
}

uint8_t stm32_i2c_driver_slave_write(uint8_t instance, const uint8_t *data, uint8_t len,
                                     uint32_t timeout_ms)
{
    I2C_HandleTypeDef *i2c = stm32_i2c_driver_get_handle(instance);

    if ((i2c == 0) || (data == 0) || (len == 0U)) {
        return 0;
    }

    return (HAL_I2C_Slave_Transmit(i2c, (uint8_t *)data, len, timeout_ms) == HAL_OK) ? 1U : 0U;
}

uint8_t stm32_i2c_driver_start_slave_receive_it(uint8_t instance, uint8_t *data, uint8_t len)
{
    I2C_HandleTypeDef *i2c = stm32_i2c_driver_get_handle(instance);

    if ((i2c == 0) || (data == 0) || (len == 0U)) {
        return 0;
    }

    return (HAL_I2C_Slave_Receive_IT(i2c, data, len) == HAL_OK) ? 1U : 0U;
}

uint8_t stm32_i2c_driver_start_slave_transmit_it(uint8_t instance, uint8_t *data, uint8_t len)
{
    I2C_HandleTypeDef *i2c = stm32_i2c_driver_get_handle(instance);

    if ((i2c == 0) || (data == 0) || (len == 0U)) {
        return 0;
    }

    return (HAL_I2C_Slave_Transmit_IT(i2c, data, len) == HAL_OK) ? 1U : 0U;
}

uint8_t stm32_i2c_driver_init(uint8_t instance)
{
    I2C_HandleTypeDef *i2c = stm32_i2c_driver_get_handle(instance);

    return ((i2c != 0) && (HAL_I2C_Init(i2c) == HAL_OK)) ? 1U : 0U;
}

uint8_t stm32_i2c_driver_deinit(uint8_t instance)
{
    I2C_HandleTypeDef *i2c = stm32_i2c_driver_get_handle(instance);

    return ((i2c != 0) && (HAL_I2C_DeInit(i2c) == HAL_OK)) ? 1U : 0U;
}
