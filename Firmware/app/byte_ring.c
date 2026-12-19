#include "byte_ring.h"

void byte_ring_init(byte_ring_t *ring, uint8_t *storage, size_t capacity) {
    ring->storage = storage;
    ring->capacity = capacity;
    ring->read_index = 0U;
    ring->count = 0U;
}

size_t byte_ring_free(const byte_ring_t *ring) {
    return ring->capacity - ring->count;
}

bool byte_ring_push(byte_ring_t *ring, const uint8_t *data, size_t length) {
    if (length > byte_ring_free(ring)) {
        return false;
    }
    for (size_t i = 0U; i < length; i++) {
        ring->storage[(ring->read_index + ring->count) % ring->capacity] = data[i];
        ring->count++;
    }
    return true;
}

size_t byte_ring_pop(byte_ring_t *ring, uint8_t *data, size_t capacity) {
    size_t popped = 0U;
    while ((popped < capacity) && (ring->count > 0U)) {
        data[popped] = ring->storage[ring->read_index];
        ring->read_index = (ring->read_index + 1U) % ring->capacity;
        ring->count--;
        popped++;
    }
    return popped;
}
