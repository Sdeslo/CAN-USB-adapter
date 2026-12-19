#include <string.h>

#include "app.h"
#include "fakes.h"
#include "test.h"

static void received_bytes_are_sent_back(void) {
    fake_host_reset();
    app_init();

    fake_host_receive("hello");
    app_step();

    CHECK_EQ(0, strcmp("hello", fake_host_sent()), "echo");
}

static void bytes_are_kept_while_the_link_is_busy(void) {
    fake_host_reset();
    app_init();
    fake_host_set_write_accepted(false);
    fake_host_receive("first");
    app_step();
    fake_host_receive("second");
    app_step();
    CHECK_EQ(0, strcmp("", fake_host_sent()), "nothing sent while busy");

    fake_host_set_write_accepted(true);
    app_step();
    app_step();

    CHECK_EQ(0, strcmp("firstsecond", fake_host_sent()), "all sent, in order");
}

void run_app_tests(void) {
    received_bytes_are_sent_back();
    bytes_are_kept_while_the_link_is_busy();
}
