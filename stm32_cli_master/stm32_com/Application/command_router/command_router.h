#ifndef COMMAND_ROUTER_H
#define COMMAND_ROUTER_H

#include <stdint.h>

void command_router_init(void);
uint8_t command_router_execute(char *line);

#endif