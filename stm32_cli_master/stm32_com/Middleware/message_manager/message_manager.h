#ifndef MESSAGE_MANAGER_H
#define MESSAGE_MANAGER_H

#include <stddef.h>
#include <stdint.h>
#include "topic_id.h"

typedef struct {
    topic_id_t topic;
    uint8_t data[TOPIC_MSG_MAX_SIZE];
    uint8_t size;
} message_manager_event_t;

void message_manager_init(void);
uint8_t message_manager_publish(topic_id_t topic, const void *msg, uint8_t size);
uint8_t message_manager_copy(topic_id_t topic, void *msg, uint8_t max_size, uint32_t *sequence);
uint32_t message_manager_sequence(topic_id_t topic);
uint8_t message_manager_enqueue(topic_id_t topic, const void *msg, uint8_t size);
uint8_t message_manager_dequeue(topic_id_t topic, void *msg, uint8_t max_size);
uint8_t message_manager_dequeue_any(message_manager_event_t *event);

#endif
