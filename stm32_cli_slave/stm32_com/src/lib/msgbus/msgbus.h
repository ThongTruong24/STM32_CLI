#ifndef MSGBUS_H
#define MSGBUS_H

#include <stddef.h>
#include <stdint.h>
#include "topic_id.h"

void msgbus_init(void);
uint8_t msgbus_publish(topic_id_t topic, const void *msg, uint8_t size);
uint8_t msgbus_copy(topic_id_t topic, void *msg, uint8_t max_size, uint32_t *sequence);
uint32_t msgbus_sequence(topic_id_t topic);

#endif
