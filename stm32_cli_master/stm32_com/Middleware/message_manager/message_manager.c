#include "message_manager.h"
#include <string.h>

typedef struct {
    uint8_t data[TOPIC_MSG_MAX_SIZE];
    uint8_t size;
    uint32_t sequence;
} message_manager_topic_t;

static message_manager_topic_t g_message_topics[TOPIC_MAX];

void message_manager_init(void)
{
    memset(g_message_topics, 0, sizeof(g_message_topics));
}

uint8_t message_manager_publish(topic_id_t topic, const void *msg, uint8_t size)
{
    if ((topic >= TOPIC_MAX) || (msg == 0) || (size > TOPIC_MSG_MAX_SIZE)) {
        return 0;
    }

    memcpy(g_message_topics[topic].data, msg, size);
    g_message_topics[topic].size = size;
    g_message_topics[topic].sequence++;
    return 1;
}

uint8_t message_manager_copy(topic_id_t topic, void *msg, uint8_t max_size, uint32_t *sequence)
{
    if ((topic >= TOPIC_MAX) || (msg == 0) || (g_message_topics[topic].size > max_size)) {
        return 0;
    }

    if ((sequence != 0) && (*sequence == g_message_topics[topic].sequence)) {
        return 0;
    }

    memset(msg, 0, max_size);
    memcpy(msg, g_message_topics[topic].data, g_message_topics[topic].size);

    if (sequence != 0) {
        *sequence = g_message_topics[topic].sequence;
    }

    return 1;
}

uint32_t message_manager_sequence(topic_id_t topic)
{
    if (topic >= TOPIC_MAX) {
        return 0;
    }

    return g_message_topics[topic].sequence;
}
