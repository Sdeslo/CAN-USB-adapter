#ifndef BYTE_RING_H
#define BYTE_RING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Fixed-size byte queue. Not interrupt safe: the caller protects it. */
typedef struct {
    uint8_t *storage;
    size_t capacity;
    size_t read_index;
    size_t count;
} byte_ring_t;

void byte_ring_init(byte_ring_t *ring, uint8_t *storage, size_t capacity);

size_t byte_ring_free(const byte_ring_t *ring);

/* Adds all `length` bytes, or none if they don't fit. */
bool byte_ring_push(byte_ring_t *ring, const uint8_t *data, size_t length);

/* Removes up to `capacity` of the oldest bytes into `data` and returns how many. */
size_t byte_ring_pop(byte_ring_t *ring, uint8_t *data, size_t capacity);

#endif
