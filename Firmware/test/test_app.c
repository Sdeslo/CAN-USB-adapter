#include <string.h>

#include "app.h"
#include "fakes.h"
#include "test.h"

#define CHECK_SENT(expected, description)                                                          \
    CHECK_EQ(0, strcmp((expected), fake_host_sent()), (description))

static void start_app(void) {
    fake_host_reset();
    fake_can_reset();
    fake_update_reset();
    fake_clock_set_ms(0U);
    app_init();
}

/* One pass reads at most 64 bytes and stops at a frame the bus can't take. */
static void run(void) {
    for (unsigned i = 0U; i < 8U; i++) {
        app_step();
    }
}

static void the_channel_is_closed_until_the_pc_opens_it(void) {
    start_app();

    fake_host_receive("t1230\r");
    run();

    CHECK_EQ(0, fake_can_is_started(), "not on the bus");
    CHECK_EQ(0U, fake_can_sent_count(), "nothing sent");
    CHECK_SENT("\a", "refused");
}

/* The lines python-can 4.7 sends for Bus(interface="slcan", bitrate=250000). */
static void python_can_opening_sequence_opens_once_without_errors(void) {
    start_app();

    fake_host_receive("C\rS5\r\rO\rO\r");
    run();

    CHECK_EQ(1U, fake_can_start_count(), "opened once");
    CHECK_EQ(250000U, fake_can_config()->bitrate, "bit rate");
    CHECK_EQ(2000000U, fake_can_config()->data_bitrate, "default data rate");
    CHECK_EQ(CAN_MODE_NORMAL, fake_can_config()->mode, "mode");
    CHECK_SENT("", "no error");
}

static void frames_go_both_ways_once_open(void) {
    const can_frame_t frame = {.id = 0x42U, .length = 2U, .data = {0xABU, 0x01U}};
    start_app();

    fake_host_receive("O\rt1232AABB\r");
    run();
    fake_can_receive(&frame);
    run();

    CHECK_EQ(1U, fake_can_sent_count(), "one frame on the bus");
    CHECK_EQ(0x123U, fake_can_sent_frame(0U)->id, "id");
    CHECK_EQ(0xBBU, fake_can_sent_frame(0U)->data[1], "data");
    CHECK_SENT("t0422AB01\r", "the received frame");
}

static void listen_only_refuses_to_send(void) {
    start_app();

    fake_host_receive("L\rt1230\r");
    run();

    CHECK_EQ(CAN_MODE_LISTEN_ONLY, fake_can_config()->mode, "mode");
    CHECK_EQ(0U, fake_can_sent_count(), "nothing sent");
    CHECK_SENT("\a", "refused");
}

static void settings_are_refused_while_open(void) {
    start_app();

    fake_host_receive("O\rS4\r");
    run();

    CHECK_SENT("\a", "refused");
}

static void loopback_lasts_until_the_channel_is_closed(void) {
    start_app();
    fake_host_receive("M2\rO\r");
    run();
    CHECK_EQ(CAN_MODE_INTERNAL_LOOPBACK, fake_can_config()->mode, "loopback");

    fake_host_receive("C\rO\r");
    run();

    CHECK_EQ(CAN_MODE_NORMAL, fake_can_config()->mode, "back to normal");
}

static void a_frame_the_bus_never_takes_is_dropped_with_an_error(void) {
    start_app();
    fake_can_set_send_accepted(false);
    fake_host_receive("O\rt1230\rC\r");
    run();
    CHECK_EQ(1, fake_can_is_started(), "still waiting for the bus, so C not read yet");

    fake_clock_set_ms(100U);
    run();

    CHECK_SENT("\a", "reported");
    CHECK_EQ(0, fake_can_is_started(), "the close got through");
}

static void unknown_and_overlong_lines_are_refused(void) {
    char overlong[160];
    memset(overlong, 'x', sizeof overlong);
    overlong[sizeof overlong - 2U] = '\r';
    overlong[sizeof overlong - 1U] = '\0';
    start_app();

    fake_host_receive("Q\r");
    fake_host_receive(overlong);
    run();

    CHECK_SENT("\a\a", "one error each");
}

static void the_version_is_reported(void) {
    start_app();

    fake_host_receive("V\r");
    run();

    CHECK_SENT("V0100\r", "version");
}

static void the_led_shows_whether_the_channel_is_open(void) {
    start_app();
    run();
    CHECK_EQ(LED_BLUE, fake_led_color(), "closed");

    fake_host_receive("O\r");
    run();
    CHECK_EQ(LED_GREEN, fake_led_color(), "open");

    fake_host_receive("C\r");
    run();
    CHECK_EQ(LED_BLUE, fake_led_color(), "closed again");
}

static void the_led_blinks_when_a_frame_passes_either_way(void) {
    const can_frame_t frame = {.id = 0x42U};
    start_app();

    fake_host_receive("O\rt1230\r");
    run();
    CHECK_EQ(LED_OFF, fake_led_color(), "sent");
    fake_clock_set_ms(1000U); /* later than any blink, so that its timing can be tuned */
    run();
    CHECK_EQ(LED_GREEN, fake_led_color(), "blink over");

    fake_can_receive(&frame);
    run();
    CHECK_EQ(LED_OFF, fake_led_color(), "received");
}

static void steady_traffic_keeps_blinking(void) {
    const can_frame_t frame = {.id = 0x42U};
    start_app();
    fake_host_receive("O\r");
    run();

    unsigned dark_ms = 0U;
    for (uint32_t now_ms = 0U; now_ms < 1000U; now_ms += 10U) {
        fake_clock_set_ms(now_ms);
        fake_can_receive(&frame);
        app_step();
        dark_ms += (fake_led_color() == LED_OFF) ? 10U : 0U;
    }

    CHECK_EQ(500U, dark_ms, "dark half of the time");
}

static void the_led_is_red_for_a_second_after_an_error(void) {
    start_app();

    fake_host_receive("Q\r");
    run();
    CHECK_EQ(LED_RED, fake_led_color(), "refused line");

    fake_clock_set_ms(999U);
    run();
    CHECK_EQ(LED_RED, fake_led_color(), "still shown");

    fake_clock_set_ms(1000U);
    run();
    CHECK_EQ(LED_BLUE, fake_led_color(), "back to the channel state");
}

static void boot_restarts_into_update_mode(void) {
    start_app();

    fake_host_receive("boot\r");
    run();

    CHECK_EQ(1U, fake_update_restart_count(), "restarted");
    CHECK_SENT("", "no error");
}

static void boot_is_refused_while_the_channel_is_open(void) {
    start_app();

    fake_host_receive("O\rboot\r");
    run();

    CHECK_EQ(0U, fake_update_restart_count(), "still running");
    CHECK_SENT("\a", "refused");
}

static void termination_is_off_at_start_and_stays_as_set(void) {
    start_app();
    CHECK_EQ(0, fake_termination_is_enabled(), "off at start");

    fake_host_receive("term1\rO\rC\r");
    run();
    CHECK_EQ(1, fake_termination_is_enabled(), "still on after closing");

    fake_host_receive("O\rterm0\r");
    run();
    CHECK_EQ(0, fake_termination_is_enabled(), "switched off while open");
    CHECK_SENT("", "no error");
}

static void received_frames_carry_a_timestamp_until_the_channel_is_closed(void) {
    const can_frame_t frame = {.id = 0x42U, .received_ms = 0x1234U};
    start_app();

    fake_host_receive("Z1\rO\r");
    run();
    fake_can_receive(&frame);
    run();
    fake_host_receive("C\rO\r");
    run();
    fake_can_receive(&frame);
    run();

    CHECK_SENT("t04201234\rt0420\r", "with, then without");
}

static void timestamps_cannot_change_while_the_channel_is_open(void) {
    start_app();

    fake_host_receive("O\rZ1\r");
    run();

    CHECK_SENT("\a", "refused");
}

static void a_bus_off_is_rejoined_and_shown_red(void) {
    start_app();
    fake_host_receive("O\r");
    run();

    fake_can_go_bus_off();
    run();

    CHECK_EQ(1U, fake_can_rejoin_count(), "rejoined once");
    CHECK_EQ(LED_RED, fake_led_color(), "shown");
    CHECK_SENT("", "nothing sent to the PC");
}

static void an_error_seen_between_two_requests_is_reported_once(void) {
    const can_status_t failing = {
        .state = CAN_STATE_WARNING, .error = CAN_ERROR_CRC, .rx_errors = 100U};
    start_app();
    fake_host_receive("O\r");
    run();
    fake_can_set_status(&failing);
    run();

    fake_host_receive("E\rE\r");
    run();

    CHECK_SENT("E1600640000\rE1000640000\r", "the error, then none");
}

static void the_status_is_refused_while_the_channel_is_closed(void) {
    start_app();

    fake_host_receive("E\r");
    run();

    CHECK_SENT("\a", "refused");
}

static void closing_the_port_closes_the_channel(void) {
    start_app();
    fake_host_receive("O\r");
    run();

    fake_host_close_port();
    run();

    CHECK_EQ(0, fake_can_is_started(), "off the bus");
    CHECK_EQ(LED_BLUE, fake_led_color(), "shown as closed");
}

static void a_half_sent_command_is_forgotten_when_the_port_closes(void) {
    start_app();
    fake_host_receive("t12");
    run();

    fake_host_close_port();
    run();
    fake_host_receive("V\r");
    run();

    CHECK_SENT("V0100\r", "answered");
}

void run_app_tests(void) {
    closing_the_port_closes_the_channel();
    a_half_sent_command_is_forgotten_when_the_port_closes();
    an_error_seen_between_two_requests_is_reported_once();
    the_status_is_refused_while_the_channel_is_closed();
    the_channel_is_closed_until_the_pc_opens_it();
    python_can_opening_sequence_opens_once_without_errors();
    frames_go_both_ways_once_open();
    listen_only_refuses_to_send();
    settings_are_refused_while_open();
    loopback_lasts_until_the_channel_is_closed();
    a_frame_the_bus_never_takes_is_dropped_with_an_error();
    unknown_and_overlong_lines_are_refused();
    the_version_is_reported();
    the_led_shows_whether_the_channel_is_open();
    the_led_blinks_when_a_frame_passes_either_way();
    steady_traffic_keeps_blinking();
    the_led_is_red_for_a_second_after_an_error();
    boot_restarts_into_update_mode();
    boot_is_refused_while_the_channel_is_open();
    termination_is_off_at_start_and_stays_as_set();
    received_frames_carry_a_timestamp_until_the_channel_is_closed();
    timestamps_cannot_change_while_the_channel_is_open();
    a_bus_off_is_rejoined_and_shown_red();
}
