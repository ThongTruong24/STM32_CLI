#include "spi_port.h"
#include "param.h"
#include "stm32_spi_driver.h"

uint8_t spi_port_is_enabled(uint8_t instance)
{
    if (instance == 1U) {
        return (param_get(PARAM_SPI1_EN) != 0) ? 1U : 0U;
    }

    if (instance == 2U) {
        return (param_get(PARAM_SPI2_EN) != 0) ? 1U : 0U;
    }

    return 0;
}

uint8_t spi_port_write(uint8_t instance, const uint8_t *data, uint8_t len, uint32_t timeout_ms)
{
    if ((data == 0) || (len == 0U) || (spi_port_is_enabled(instance) == 0U)) {
        return 0;
    }

    return stm32_spi_driver_write(instance, data, len, timeout_ms);
}

uint8_t spi_port_read(uint8_t instance, uint8_t *data, uint8_t len, uint32_t timeout_ms)
{
    if ((data == 0) || (len == 0U) || (spi_port_is_enabled(instance) == 0U)) {
        return 0;
    }

    return stm32_spi_driver_read(instance, data, len, timeout_ms);
}

uint8_t spi_port_transfer(uint8_t instance, const uint8_t *tx, uint8_t *rx, uint8_t len,
                         uint32_t timeout_ms)
{
    if ((tx == 0) || (rx == 0) || (len == 0U) || (spi_port_is_enabled(instance) == 0U)) {
        return 0;
    }

    return stm32_spi_driver_transfer(instance, tx, rx, len, timeout_ms);
}

uint8_t spi_port_is_slave(uint8_t instance)
{
    return stm32_spi_driver_is_slave(instance);
}

uint8_t spi_port_start_slave_transfer_it(uint8_t instance, uint8_t *tx, uint8_t *rx,
                                         uint8_t len)
{
    return stm32_spi_driver_start_slave_transfer_it(instance, tx, rx, len);
}

uint8_t spi_port_abort_it(uint8_t instance)
{
    return stm32_spi_driver_abort_it(instance);
}
