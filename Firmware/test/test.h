#ifndef TEST_H
#define TEST_H

#include <stdio.h>

extern unsigned test_checks;
extern unsigned test_failures;

#define CHECK_EQ(expected, actual, description)                                                    \
    do {                                                                                           \
        const unsigned long expected_value = (unsigned long)(expected);                            \
        const unsigned long actual_value = (unsigned long)(actual);                                \
        test_checks++;                                                                             \
        if (expected_value != actual_value) {                                                      \
            test_failures++;                                                                       \
            printf("FAIL %s:%d %s: expected %lu, got %lu\n", __FILE__, __LINE__, (description),    \
                   expected_value, actual_value);                                                  \
        }                                                                                          \
    } while (0)

void run_status_led_tests(void);
void run_app_tests(void);

#endif
