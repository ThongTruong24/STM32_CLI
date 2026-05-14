#include "message_manager.h"
#include <string.h>
#include "stm32f1xx.h"

typedef struct {
    uint8_t data[TOPIC_MSG_MAX_SIZE];
    uint8_t size;
    uint32_t sequence;
} message_manager_topic_t;

#define MESSAGE_MANAGER_EVENT_QUEUE_LEN 8U

static message_manager_topic_t g_message_topics[TOPIC_MAX];
static message_manager_event_t g_event_queue[MESSAGE_MANAGER_EVENT_QUEUE_LEN];
static uint8_t g_event_head;
static uint8_t g_event_tail;
static uint8_t g_event_count;

static uint32_t message_manager_lock(void)
{
    uint32_t primask = __get_PRIMASK();

    __disable_irq();
    return primask;
}

static void message_manager_unlock(uint32_t primask)
{
    __set_PRIMASK(primask);
}

void message_manager_init(void)
{
    memset(g_message_topics, 0, sizeof(g_message_topics));
    memset(g_event_queue, 0, sizeof(g_event_queue));
    g_event_head = 0;
    g_event_tail = 0;
    g_event_count = 0;
}

uint8_t message_manager_publish(topic_id_t topic, const void *msg, uint8_t size)
{
    uint32_t lock;

    if ((topic >= TOPIC_MAX) || (msg == 0) || (size > TOPIC_MSG_MAX_SIZE)) {
        return 0;
    }

    lock = message_manager_lock();
    memcpy(g_message_topics[topic].data, msg, size);
    g_message_topics[topic].size = size;
    g_message_topics[topic].sequence++;
    message_manager_unlock(lock);
    return 1;
}

uint8_t message_manager_copy(topic_id_t topic, void *msg, uint8_t max_size, uint32_t *sequence)
{
    uint32_t lock;
    uint8_t size;

    if ((topic >= TOPIC_MAX) || (msg == 0)) {
        return 0;
    }

    lock = message_manager_lock();

    if (g_message_topics[topic].size > max_size) {
        message_manager_unlock(lock);
        return 0;
    }

    if ((sequence != 0) && (*sequence == g_message_topics[topic].sequence)) {
        message_manager_unlock(lock);
        return 0;
    }

    size = g_message_topics[topic].size;
    memset(msg, 0, max_size);
    memcpy(msg, g_message_topics[topic].data, size);

    if (sequence != 0) {
        *sequence = g_message_topics[topic].sequence;
    }

    message_manager_unlock(lock);
    return 1;
}

uint32_t message_manager_sequence(topic_id_t topic)
{
    uint32_t lock;
    uint32_t sequence;

    if (topic >= TOPIC_MAX) {
        return 0;
    }

    lock = message_manager_lock();
    sequence = g_message_topics[topic].sequence;
    message_manager_unlock(lock);

    return sequence;
}

uint8_t message_manager_enqueue(topic_id_t topic, const void *msg, uint8_t size)
{
    message_manager_event_t *event;
    uint32_t lock;

    if ((topic >= TOPIC_MAX) || (msg == 0) || (size > TOPIC_MSG_MAX_SIZE)) {
        return 0;
    }

    lock = message_manager_lock();

    if (g_event_count >= MESSAGE_MANAGER_EVENT_QUEUE_LEN) {
        message_manager_unlock(lock);
        return 0;
    }

    event = &g_event_queue[g_event_head];
    event->topic = topic;
    event->size = size;
    memcpy(event->data, msg, size);

    g_event_head++;
    if (g_event_head >= MESSAGE_MANAGER_EVENT_QUEUE_LEN) {
        g_event_head = 0;
    }

    g_event_count++;
    message_manager_unlock(lock);
    return 1;
}

uint8_t message_manager_dequeue(topic_id_t topic, void *msg, uint8_t max_size)
{
    uint8_t index;
    uint8_t previous;
    uint8_t scan;
    message_manager_event_t *event;
    uint32_t lock;

    if ((topic >= TOPIC_MAX) || (msg == 0)) {
        return 0;
    }

    lock = message_manager_lock();

    if (g_event_count == 0U) {
        message_manager_unlock(lock);
        return 0;
    }

    index = g_event_tail;
    previous = MESSAGE_MANAGER_EVENT_QUEUE_LEN;

    for (scan = 0; scan < g_event_count; scan++) {
        event = &g_event_queue[index];

        if (event->topic == topic) {
            if (event->size > max_size) {
                message_manager_unlock(lock);
                return 0;
            }

            memset(msg, 0, max_size);
            memcpy(msg, event->data, event->size);

            while (index != g_event_tail) {
                previous = (index == 0U) ? (MESSAGE_MANAGER_EVENT_QUEUE_LEN - 1U) : (uint8_t)(index - 1U);
                g_event_queue[index] = g_event_queue[previous];
                index = previous;
            }

            g_event_tail++;
            if (g_event_tail >= MESSAGE_MANAGER_EVENT_QUEUE_LEN) {
                g_event_tail = 0;
            }

            g_event_count--;
            message_manager_unlock(lock);
            return 1;
        }

        index++;
        if (index >= MESSAGE_MANAGER_EVENT_QUEUE_LEN) {
            index = 0;
        }
    }

    (void)previous;
    message_manager_unlock(lock);
    return 0;
}

uint8_t message_manager_dequeue_any(message_manager_event_t *event)
{
    uint32_t lock;

    if (event == 0) {
        return 0;
    }

    lock = message_manager_lock();

    if (g_event_count == 0U) {
        message_manager_unlock(lock);
        return 0;
    }

    *event = g_event_queue[g_event_tail];

    g_event_tail++;
    if (g_event_tail >= MESSAGE_MANAGER_EVENT_QUEUE_LEN) {
        g_event_tail = 0;
    }

    g_event_count--;
    message_manager_unlock(lock);
    return 1;
}
