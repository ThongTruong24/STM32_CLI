#ifndef GPIO_PORT_H
#define GPIO_PORT_H

#include <stdint.h>

void gpio_port_init(void);
void gpio_port_on(void);
void gpio_port_off(void);
void gpio_port_toggle(void);
void gpio_port_write(uint8_t enabled);

#endif
