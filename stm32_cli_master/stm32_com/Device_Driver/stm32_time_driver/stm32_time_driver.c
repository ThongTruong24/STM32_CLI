#include "stm32_time_driver.h"
#include "stm32f1xx_hal.h"

uint32_t stm32_time_driver_get_ms(void)
{
    return HAL_GetTick();
}
