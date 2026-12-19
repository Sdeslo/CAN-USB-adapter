#include <string.h>

#include "byte_ring.h"
#include "test.h"

#define CAPACITY_BYTES (4U)

static void bytes_come_out_in_order_across_the_wrap(void) {
    uint8_t storage[CAPACITY_BYTES];
    uint8_t out[CAPACITY_BYTES] = {0U};
    byte_ring_t ring;
    byte_ring_init(&ring, storage, sizeof storage);

    (void)byte_ring_push(&ring, (const uint8_t *)"abc", 3U);
    CHECK_EQ(2U, byte_ring_pop(&ring, out, 2U), "pop is limited by the caller's capacity");
    CHECK_EQ(1, byte_ring_push(&ring, (const uint8_t *)"def", 3U), "fits after the pop");

    CHECK_EQ(4U, byte_ring_pop(&ring, out, sizeof out), "everything left");
    CHECK_EQ(0, memcmp("cdef", out, 4U), "order");
    CHECK_EQ(0U, byte_ring_pop(&ring, out, sizeof out), "empty");
}

static void a_push_that_does_not_fit_adds_nothing(void) {
    uint8_t storage[CAPACITY_BYTES];
    byte_ring_t ring;
    byte_ring_init(&ring, storage, sizeof storage);
    (void)byte_ring_push(&ring, (const uint8_t *)"abc", 3U);

    CHECK_EQ(0, byte_ring_push(&ring, (const uint8_t *)"de", 2U), "refused");
    CHECK_EQ(1U, byte_ring_free(&ring), "unchanged");
}

void run_byte_ring_tests(void) {
    bytes_come_out_in_order_across_the_wrap();
    a_push_that_does_not_fit_adds_nothing();
}
