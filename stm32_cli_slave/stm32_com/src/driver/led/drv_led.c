#include "drv_led.h"
#include "main.h"

#define LED_GPIO_PORT GPIOC
#define LED_GPIO_PIN GPIO_PIN_13
#define LED_ACTIVE_LOW 1

void drv_led_init(void)
{
    drv_led_off();
}

void drv_led_on(void)
{
#if LED_ACTIVE_LOW
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_PIN, GPIO_PIN_RESET);
#else
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_PIN, GPIO_PIN_SET);
#endif
}

void drv_led_off(void)
{
#if LED_ACTIVE_LOW
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_PIN, GPIO_PIN_SET);
#else
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GPIO_PIN, GPIO_PIN_RESET);
#endif
}

void drv_led_toggle(void)
{
    HAL_GPIO_TogglePin(LED_GPIO_PORT, LED_GPIO_PIN);
}

void drv_led_write(uint8_t enabled)
{
    if (enabled != 0U) {
        drv_led_on();
    } else {
        drv_led_off();
    }
}
