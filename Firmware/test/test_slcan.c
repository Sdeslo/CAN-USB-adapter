#include <string.h>

#include "slcan.h"
#include "test.h"

static slcan_command_t parse(const char *line) {
    slcan_command_t command;
    slcan_parse(line, strlen(line), &command);
    return command;
}

/* Every frame letter: reading a line then writing the frame gives the line back. */
static void every_frame_type_survives_a_round_trip(void) {
    static const char *const LINES[] = {
        "t7FF2AABB",
        "T1FFFFFFF0",
        "r1238",
        "R000001234",
        "d1239000102030405060708090A0B",
        "D000001231FF",
        "b0010",
        "B1234567890102030405060708090A0B0C",
    };

    for (size_t i = 0U; i < (sizeof LINES / sizeof LINES[0]); i++) {
        const slcan_command_t command = parse(LINES[i]);
        char written[SLCAN_LINE_MAX_BYTES];
        const size_t length = slcan_format_frame(&command.frame, written);

        CHECK_EQ(SLCAN_FRAME, command.type, LINES[i]);
        CHECK_EQ(strlen(LINES[i]) + 1U, length, LINES[i]);
        CHECK_EQ(0, memcmp(LINES[i], written, length - 1U), LINES[i]);
    }
}

static void a_frame_line_is_read_into_its_fields(void) {
    const slcan_command_t command = parse("B000001239000102030405060708090a0b");

    CHECK_EQ(SLCAN_FRAME, command.type, "lower-case hex is accepted");
    CHECK_EQ(0x123U, command.frame.id, "id");
    CHECK_EQ(1, command.frame.is_extended, "extended");
    CHECK_EQ(1, command.frame.is_fd, "FD");
    CHECK_EQ(1, command.frame.has_bit_rate_switch, "BRS");
    CHECK_EQ(12U, command.frame.length, "code 9 is 12 bytes");
    CHECK_EQ(0x0BU, command.frame.data[11], "last byte");
}

static void the_longest_frame_fits_in_a_line(void) {
    const can_frame_t frame = {.id = 0x1FFFFFFFU,
                               .is_extended = true,
                               .is_fd = true,
                               .has_bit_rate_switch = true,
                               .length = 64U};
    char line[SLCAN_LINE_MAX_BYTES];

    CHECK_EQ(SLCAN_LINE_MAX_BYTES, slcan_format_frame(&frame, line), "length");
}

static void malformed_lines_are_invalid(void) {
    static const char *const LINES[] = {
        "t12",     /* cut short */
        "t1231",   /* data missing */
        "t1230AA", /* data too long */
        "t8000",   /* id above 11 bits */
        "t1239",   /* classic length above 8 */
        "t12G0",   /* not hex */
        "t1231A",  /* half a byte */
        "S7",      /* 750 kbit/s */
        "S",       /* no digit */
        "Y3",      /* no such data rate */
        "M3",      /* no such mode */
        "OO",      /* extra text */
        "?",
    };

    for (size_t i = 0U; i < (sizeof LINES / sizeof LINES[0]); i++) {
        CHECK_EQ(SLCAN_INVALID, parse(LINES[i]).type, LINES[i]);
    }
}

static void bit_rate_commands_give_bits_per_second(void) {
    CHECK_EQ(500000U, parse("S6").bitrate, "S6");
    CHECK_EQ(1000000U, parse("S8").bitrate, "S8");
    CHECK_EQ(5000000U, parse("Y5").bitrate, "Y5");
}

/* Restarting the board must take exactly this word. */
static void only_the_exact_word_boot_asks_for_update_mode(void) {
    static const char *const OTHERS[] = {"Boot", "BOOT", "boo", "boot1", " boot"};

    CHECK_EQ(SLCAN_ENTER_UPDATE_MODE, parse("boot").type, "boot");
    for (size_t i = 0U; i < (sizeof OTHERS / sizeof OTHERS[0]); i++) {
        CHECK_EQ(SLCAN_INVALID, parse(OTHERS[i]).type, OTHERS[i]);
    }
}

static void term1_and_term0_switch_the_termination(void) {
    static const char *const OTHERS[] = {"term", "term2", "term10", "TERM1"};

    CHECK_EQ(SLCAN_SET_TERMINATION, parse("term1").type, "term1");
    CHECK_EQ(1, parse("term1").termination_enabled, "on");
    CHECK_EQ(SLCAN_SET_TERMINATION, parse("term0").type, "term0");
    CHECK_EQ(0, parse("term0").termination_enabled, "off");
    for (size_t i = 0U; i < (sizeof OTHERS / sizeof OTHERS[0]); i++) {
        CHECK_EQ(SLCAN_INVALID, parse(OTHERS[i]).type, OTHERS[i]);
    }
}

void run_slcan_tests(void) {
    every_frame_type_survives_a_round_trip();
    a_frame_line_is_read_into_its_fields();
    the_longest_frame_fits_in_a_line();
    malformed_lines_are_invalid();
    bit_rate_commands_give_bits_per_second();
    only_the_exact_word_boot_asks_for_update_mode();
    term1_and_term0_switch_the_termination();
}
