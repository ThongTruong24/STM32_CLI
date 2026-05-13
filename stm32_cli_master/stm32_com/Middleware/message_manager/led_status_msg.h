#ifndef LED_STATUS_MSG_H
#define LED_STATUS_MSG_H

#include <stdint.h>

typedef enum {
    LED_STATE_OFF = 0,
    LED_STATE_ON = 1
} led_state_t;

typedef struct {
    uint8_t led_id;
    uint8_t state;
    uint8_t blinking;
    uint8_t reserved;
    uint16_t hz;
    uint16_t remaining_count;
} led_status_msg_t;

#define LED_STATUS_MSG_SIZE 8U

typedef char led_status_msg_size_check[(sizeof(led_status_msg_t) == LED_STATUS_MSG_SIZE) ? 1 : -1];

#endif
