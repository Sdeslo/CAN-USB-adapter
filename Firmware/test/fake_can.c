#include <string.h>

#include "can_port.h"
#include "fakes.h"

#define FAKE_FRAMES (8U)

static can_frame_t sent[FAKE_FRAMES];
static unsigned sent_count;
static bool send_accepted;
static can_frame_t received;
static bool has_received;
static bool is_started;
static unsigned start_count;
static can_config_t last_config;
static bool is_bus_off;
static unsigned rejoin_count;

void fake_can_reset(void) {
    is_bus_off = false;
    rejoin_count = 0U;
    memset(sent, 0, sizeof sent);
    sent_count = 0U;
    send_accepted = true;
    has_received = false;
    is_started = false;
    start_count = 0U;
    memset(&last_config, 0, sizeof last_config);
}

bool fake_can_is_started(void) {
    return is_started;
}

unsigned fake_can_start_count(void) {
    return start_count;
}

const can_config_t *fake_can_config(void) {
    return &last_config;
}

void fake_can_receive(const can_frame_t *frame) {
    received = *frame;
    has_received = true;
}

void fake_can_set_send_accepted(bool accepted) {
    send_accepted = accepted;
}

unsigned fake_can_sent_count(void) {
    return sent_count;
}

const can_frame_t *fake_can_sent_frame(unsigned index) {
    return &sent[index % FAKE_FRAMES];
}

void fake_can_go_bus_off(void) {
    is_bus_off = true;
}

unsigned fake_can_rejoin_count(void) {
    return rejoin_count;
}

bool can_port_rejoin_if_bus_off(void) {
    if (!is_bus_off) {
        return false;
    }
    is_bus_off = false;
    rejoin_count++;
    return true;
}

bool can_port_start(const can_config_t *config) {
    last_config = *config;
    is_started = true;
    start_count++;
    return true;
}

void can_port_stop(void) {
    is_started = false;
}

bool can_port_send(const can_frame_t *frame) {
    if (!send_accepted || (sent_count >= FAKE_FRAMES)) {
        return false;
    }
    sent[sent_count] = *frame;
    sent_count++;
    return true;
}

bool can_port_receive(can_frame_t *frame) {
    if (!has_received) {
        return false;
    }
    *frame = received;
    has_received = false;
    return true;
}
