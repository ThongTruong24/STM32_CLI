#include "system_time_port.h"
#include "stm32_time_driver.h"

uint32_t system_time_port_get_ms(void)
{
    return stm32_time_driver_get_ms();
}
