#include "drv_i2c.h"
#include "main.h"
#include "param.h"

extern I2C_HandleTypeDef hi2c1;
extern I2C_HandleTypeDef hi2c2;

static I2C_HandleTypeDef *select_i2c(uint8_t instance)
{
    if (instance == 1U) {
        return &hi2c1;
    }

    if (instance == 2U) {
        return &hi2c2;
    }

    return 0;
}

uint8_t drv_i2c_is_enabled(uint8_t instance)
{
    if (instance == 1U) {
        return (param_get(PARAM_I2C1_EN) != 0) ? 1U : 0U;
    }

    if (instance == 2U) {
        return (param_get(PARAM_I2C2_EN) != 0) ? 1U : 0U;
    }

    return 0;
}

uint8_t drv_i2c_master_write(uint8_t instance, uint8_t addr7, const uint8_t *data, uint8_t len,
                             uint32_t timeout_ms)
{
    I2C_HandleTypeDef *i2c = select_i2c(instance);

    if ((i2c == 0) || (data == 0) || (len == 0U) || (drv_i2c_is_enabled(instance) == 0U)) {
        return 0;
    }

    return (HAL_I2C_Master_Transmit(i2c, (uint16_t)(addr7 << 1), (uint8_t *)data, len,
                                    timeout_ms) == HAL_OK) ? 1U : 0U;
}

uint8_t drv_i2c_master_read(uint8_t instance, uint8_t addr7, uint8_t *data, uint8_t len,
                            uint32_t timeout_ms)
{
    I2C_HandleTypeDef *i2c = select_i2c(instance);

    if ((i2c == 0) || (data == 0) || (len == 0U) || (drv_i2c_is_enabled(instance) == 0U)) {
        return 0;
    }

    return (HAL_I2C_Master_Receive(i2c, (uint16_t)(addr7 << 1), data, len,
                                   timeout_ms) == HAL_OK) ? 1U : 0U;
}

uint8_t drv_i2c_slave_write(uint8_t instance, const uint8_t *data, uint8_t len,
                            uint32_t timeout_ms)
{
    I2C_HandleTypeDef *i2c = select_i2c(instance);

    if ((i2c == 0) || (data == 0) || (len == 0U) || (drv_i2c_is_enabled(instance) == 0U)) {
        return 0;
    }

    return (HAL_I2C_Slave_Transmit(i2c, (uint8_t *)data, len, timeout_ms) == HAL_OK) ? 1U : 0U;
}
