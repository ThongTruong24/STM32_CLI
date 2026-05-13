#include "i2c_port.h"
#include "param.h"
#include "stm32_i2c_driver.h"

uint8_t i2c_port_is_enabled(uint8_t instance)
{
    if (instance == 1U) {
        return (param_get(PARAM_I2C1_EN) != 0) ? 1U : 0U;
    }

    if (instance == 2U) {
        return (param_get(PARAM_I2C2_EN) != 0) ? 1U : 0U;
    }

    return 0;
}

uint8_t i2c_port_master_write(uint8_t instance, uint8_t addr7, const uint8_t *data, uint8_t len,
                             uint32_t timeout_ms)
{
    if ((data == 0) || (len == 0U) || (i2c_port_is_enabled(instance) == 0U)) {
        return 0;
    }

    return stm32_i2c_driver_master_write(instance, addr7, data, len, timeout_ms);
}

uint8_t i2c_port_master_read(uint8_t instance, uint8_t addr7, uint8_t *data, uint8_t len,
                            uint32_t timeout_ms)
{
    if ((data == 0) || (len == 0U) || (i2c_port_is_enabled(instance) == 0U)) {
        return 0;
    }

    return stm32_i2c_driver_master_read(instance, addr7, data, len, timeout_ms);
}

uint8_t i2c_port_slave_write(uint8_t instance, const uint8_t *data, uint8_t len,
                            uint32_t timeout_ms)
{
    if ((data == 0) || (len == 0U) || (i2c_port_is_enabled(instance) == 0U)) {
        return 0;
    }

    return stm32_i2c_driver_slave_write(instance, data, len, timeout_ms);
}

uint8_t i2c_port_start_slave_receive_it(uint8_t instance, uint8_t *data, uint8_t len)
{
    return stm32_i2c_driver_start_slave_receive_it(instance, data, len);
}

uint8_t i2c_port_start_slave_transmit_it(uint8_t instance, uint8_t *data, uint8_t len)
{
    return stm32_i2c_driver_start_slave_transmit_it(instance, data, len);
}
