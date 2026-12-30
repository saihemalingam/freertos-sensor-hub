/**
 * @file ring_buffer.h
 * @brief Fixed-size byte ring buffer (single producer / single consumer).
 * Personal portfolio project; original code, no employer material.
 */
#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define RING_BUFFER_CAPACITY (128U)

typedef struct {
    uint8_t storage[RING_BUFFER_CAPACITY];
    size_t  head;   /* write index */
    size_t  tail;   /* read index */
    size_t  count;
} ring_buffer_t;

void   ring_buffer_init(ring_buffer_t *rb);
bool   ring_buffer_push(ring_buffer_t *rb, uint8_t byte);  /* false if full */
bool   ring_buffer_pop(ring_buffer_t *rb, uint8_t *out_byte);
size_t ring_buffer_count(const ring_buffer_t *rb);
bool   ring_buffer_is_full(const ring_buffer_t *rb);
bool   ring_buffer_is_empty(const ring_buffer_t *rb);

#endif /* RING_BUFFER_H */
