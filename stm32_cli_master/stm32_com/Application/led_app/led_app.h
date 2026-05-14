#ifndef LED_APP_H
#define LED_APP_H

#include "led_control_msg.h"

void led_app_init(void);
void led_app_update(void);
void led_app_handle_control(const led_control_msg_t *msg);

#endif
