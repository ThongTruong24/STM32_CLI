#ifndef DRV_LED_H
#define DRV_LED_H

#include <stdint.h>

void drv_led_init(void);
void drv_led_on(void);
void drv_led_off(void);
void drv_led_toggle(void);
void drv_led_write(uint8_t enabled);

#endif
