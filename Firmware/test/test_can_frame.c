#include "can_frame.h"
#include "test.h"

static void only_lengths_the_bus_can_carry_are_valid(void) {
    const can_frame_t classic_8 = {.length = 8U};
    const can_frame_t classic_12 = {.length = 12U};
    const can_frame_t fd_12 = {.is_fd = true, .length = 12U};
    const can_frame_t fd_13 = {.is_fd = true, .length = 13U};

    CHECK_EQ(1, can_frame_is_valid(&classic_8), "classic 8");
    CHECK_EQ(0, can_frame_is_valid(&classic_12), "classic 12");
    CHECK_EQ(1, can_frame_is_valid(&fd_12), "FD 12");
    CHECK_EQ(0, can_frame_is_valid(&fd_13), "FD 13");
}

static void ids_must_fit_their_format(void) {
    const can_frame_t standard_too_big = {.id = 0x800U};
    const can_frame_t extended = {.id = 0x800U, .is_extended = true};

    CHECK_EQ(0, can_frame_is_valid(&standard_too_big), "12-bit standard id");
    CHECK_EQ(1, can_frame_is_valid(&extended), "same id as extended");
}

static void length_codes_match_the_can_fd_table(void) {
    CHECK_EQ(8U, can_frame_dlc_from_length(8U), "8 bytes");
    CHECK_EQ(9U, can_frame_dlc_from_length(12U), "12 bytes");
    CHECK_EQ(15U, can_frame_dlc_from_length(64U), "64 bytes");
    CHECK_EQ(48U, can_frame_length_from_dlc(14U, true), "FD code 14");
    CHECK_EQ(8U, can_frame_length_from_dlc(14U, false), "classic never exceeds 8");
}

void run_can_frame_tests(void) {
    only_lengths_the_bus_can_carry_are_valid();
    ids_must_fit_their_format();
    length_codes_match_the_can_fd_table();
}
