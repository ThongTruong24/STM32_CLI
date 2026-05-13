#include "board_config.h"
#include "main.h"
#include "param.h"

extern I2C_HandleTypeDef hi2c1;
extern I2C_HandleTypeDef hi2c2;
extern SPI_HandleTypeDef hspi1;
extern SPI_HandleTypeDef hspi2;
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;

static uint8_t apply_i2c(uint8_t instance, board_config_action_t action)
{
    I2C_HandleTypeDef *handle = 0;

    if (instance == 1U) {
        handle = &hi2c1;
    } else if (instance == 2U) {
        handle = &hi2c2;
    }

    if (handle == 0) {
        return 0;
    }

    return (action == BOARD_CONFIG_ENABLE) ?
        (HAL_I2C_Init(handle) == HAL_OK) :
        (HAL_I2C_DeInit(handle) == HAL_OK);
}

static uint8_t apply_spi(uint8_t instance, board_config_action_t action)
{
    SPI_HandleTypeDef *handle = 0;

    if (instance == 1U) {
        handle = &hspi1;
    } else if (instance == 2U) {
        handle = &hspi2;
    }

    if (handle == 0) {
        return 0;
    }

    return (action == BOARD_CONFIG_ENABLE) ?
        (HAL_SPI_Init(handle) == HAL_OK) :
        (HAL_SPI_DeInit(handle) == HAL_OK);
}

static uint8_t apply_uart(uint8_t instance, board_config_action_t action)
{
    UART_HandleTypeDef *handle = 0;

    if (instance == 1U) {
        handle = &huart1;
    } else if (instance == 2U) {
        handle = &huart2;
    }

    if (handle == 0) {
        return 0;
    }

    return (action == BOARD_CONFIG_ENABLE) ?
        (HAL_UART_Init(handle) == HAL_OK) :
        (HAL_UART_DeInit(handle) == HAL_OK);
}

uint8_t board_config_apply(const board_config_msg_t *msg)
{
    uint8_t ok;

    if (msg == 0) {
        return 0;
    }

    switch (msg->bus) {
    case BOARD_BUS_I2C:
        ok = apply_i2c(msg->instance, msg->action);
        if (ok != 0U) {
            if (msg->instance == 1U) {
                (void)param_set(PARAM_I2C1_EN, msg->action == BOARD_CONFIG_ENABLE);
            } else if (msg->instance == 2U) {
                (void)param_set(PARAM_I2C2_EN, msg->action == BOARD_CONFIG_ENABLE);
            }
        }
        return ok;
    case BOARD_BUS_SPI:
        ok = apply_spi(msg->instance, msg->action);
        if (ok != 0U) {
            if (msg->instance == 1U) {
                (void)param_set(PARAM_SPI1_EN, msg->action == BOARD_CONFIG_ENABLE);
            } else if (msg->instance == 2U) {
                (void)param_set(PARAM_SPI2_EN, msg->action == BOARD_CONFIG_ENABLE);
            }
        }
        return ok;
    case BOARD_BUS_UART:
        ok = apply_uart(msg->instance, msg->action);
        if ((ok != 0U) && (msg->instance == 1U)) {
            (void)param_set(PARAM_UART1_EN, msg->action == BOARD_CONFIG_ENABLE);
        }
        return ok;
    default:
        return 0;
    }
}

const char *board_config_bus_name(board_bus_t bus)
{
    switch (bus) {
    case BOARD_BUS_I2C:
        return "i2c";
    case BOARD_BUS_SPI:
        return "spi";
    case BOARD_BUS_UART:
        return "uart";
    default:
        return "unknown";
    }
}
