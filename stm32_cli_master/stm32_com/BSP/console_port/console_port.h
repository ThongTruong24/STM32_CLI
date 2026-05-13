#ifndef CONSOLE_PORT_H
#define CONSOLE_PORT_H

#include <stdint.h>

uint8_t console_port_write(const uint8_t *data, uint16_t len, uint32_t timeout_ms);

#endif
