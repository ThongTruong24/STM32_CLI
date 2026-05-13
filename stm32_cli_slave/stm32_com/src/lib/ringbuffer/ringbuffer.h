#ifndef RINGBUFFER_H
#define RINGBUFFER_H

#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint8_t *buffer;
    uint16_t size;
    volatile uint16_t head;
    volatile uint16_t tail;
} ringbuffer_t;

void ringbuffer_init(ringbuffer_t *rb, uint8_t *storage, uint16_t size);
uint8_t ringbuffer_push(ringbuffer_t *rb, uint8_t data);
uint8_t ringbuffer_pop(ringbuffer_t *rb, uint8_t *data);
uint16_t ringbuffer_available(const ringbuffer_t *rb);

#endif
