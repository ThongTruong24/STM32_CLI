#include "ringbuffer.h"

void ringbuffer_init(ringbuffer_t *rb, uint8_t *storage, uint16_t size)
{
    rb->buffer = storage;
    rb->size = size;
    rb->head = 0;
    rb->tail = 0;
}

uint8_t ringbuffer_push(ringbuffer_t *rb, uint8_t data)
{
    uint16_t next = (uint16_t)((rb->head + 1U) % rb->size);

    if (next == rb->tail) {
        return 0;
    }

    rb->buffer[rb->head] = data;
    rb->head = next;
    return 1;
}

uint8_t ringbuffer_pop(ringbuffer_t *rb, uint8_t *data)
{
    if (rb->head == rb->tail) {
        return 0;
    }

    *data = rb->buffer[rb->tail];
    rb->tail = (uint16_t)((rb->tail + 1U) % rb->size);
    return 1;
}

uint16_t ringbuffer_available(const ringbuffer_t *rb)
{
    if (rb->head >= rb->tail) {
        return (uint16_t)(rb->head - rb->tail);
    }

    return (uint16_t)(rb->size - rb->tail + rb->head);
}
