#ifndef LED_CONTROL_MSG_H
#define LED_CONTROL_MSG_H

#include <stdint.h>

typedef enum {
    LED_CMD_OFF = 0,
    LED_CMD_ON,
    LED_CMD_TOGGLE,
    LED_CMD_BLINK,
    LED_CMD_BLINK_HZ_COUNT
} led_cmd_t;

typedef struct {
    uint8_t led_id;
    uint8_t command;
    uint16_t period_ms;
    uint16_t hz;
    uint16_t count;
} led_control_msg_t;

#define LED_CONTROL_MSG_SIZE 8U

typedef char led_control_msg_size_check[(sizeof(led_control_msg_t) == LED_CONTROL_MSG_SIZE) ? 1 : -1];

#endif
