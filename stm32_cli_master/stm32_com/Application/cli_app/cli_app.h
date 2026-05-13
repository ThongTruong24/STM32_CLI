#ifndef CLI_APP_H
#define CLI_APP_H

#include <stdint.h>

void cli_app_init(void);
void cli_app_rx_byte(uint8_t byte);
void cli_app_update(void);
void cli_app_write(const char *text);

#endif
