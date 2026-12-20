#include <stdio.h>

#include "test.h"

unsigned test_checks;
unsigned test_failures;

int main(void) {
    run_byte_ring_tests();
    run_can_frame_tests();
    run_slcan_tests();
    run_app_tests();

    printf("%u checks, %u failed\n", test_checks, test_failures);
    return (test_failures == 0U) ? 0 : 1;
}
