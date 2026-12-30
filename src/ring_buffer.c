#include "ring_buffer.h"

#include <string.h>

void ring_buffer_init(ring_buffer_t *rb)
{
    if (rb != NULL) {
        (void)memset(rb, 0, sizeof(*rb));
    }
}

bool ring_buffer_push(ring_buffer_t *rb, uint8_t byte)
{
    bool pushed = false;

    if ((rb != NULL) && (rb->count < RING_BUFFER_CAPACITY)) {
        rb->storage[rb->head] = byte;
        rb->head = (rb->head + 1U) % RING_BUFFER_CAPACITY;
        rb->count++;
        pushed = true;
    }
    return pushed;
}

bool ring_buffer_pop(ring_buffer_t *rb, uint8_t *out_byte)
{
    bool popped = false;

    if ((rb != NULL) && (out_byte != NULL) && (rb->count > 0U)) {
        *out_byte = rb->storage[rb->tail];
        rb->tail = (rb->tail + 1U) % RING_BUFFER_CAPACITY;
        rb->count--;
        popped = true;
    }
    return popped;
}

size_t ring_buffer_count(const ring_buffer_t *rb)
{
    return (rb != NULL) ? rb->count : 0U;
}

bool ring_buffer_is_full(const ring_buffer_t *rb)
{
    return (rb != NULL) && (rb->count == RING_BUFFER_CAPACITY);
}

bool ring_buffer_is_empty(const ring_buffer_t *rb)
{
    return (rb == NULL) || (rb->count == 0U);
}
