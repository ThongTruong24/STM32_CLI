#include "gpio_port.h"
#include "main.h"
#include "stm32_gpio_driver.h"

#define LED_GPIO_PORT GPIOC
#define LED_GPIO_PIN GPIO_PIN_13
#define LED_ACTIVE_LOW 1

void gpio_port_init(void)
{
    gpio_port_off();
}

void gpio_port_on(void)
{
#if LED_ACTIVE_LOW
    stm32_gpio_driver_write(LED_GPIO_PORT, LED_GPIO_PIN, GPIO_PIN_RESET);
#else
    stm32_gpio_driver_write(LED_GPIO_PORT, LED_GPIO_PIN, GPIO_PIN_SET);
#endif
}

void gpio_port_off(void)
{
#if LED_ACTIVE_LOW
    stm32_gpio_driver_write(LED_GPIO_PORT, LED_GPIO_PIN, GPIO_PIN_SET);
#else
    stm32_gpio_driver_write(LED_GPIO_PORT, LED_GPIO_PIN, GPIO_PIN_RESET);
#endif
}

void gpio_port_toggle(void)
{
    stm32_gpio_driver_toggle(LED_GPIO_PORT, LED_GPIO_PIN);
}

void gpio_port_write(uint8_t enabled)
{
    if (enabled != 0U) {
        gpio_port_on();
    } else {
        gpio_port_off();
    }
}
