#include <string.h>

#include "fakes.h"
#include "host_port.h"

#define FAKE_CAPACITY_BYTES (256U)

static char received[FAKE_CAPACITY_BYTES];
static size_t received_length;
static size_t received_offset;
static char sent[FAKE_CAPACITY_BYTES];
static size_t sent_length;
static bool write_accepted;
static bool port_closed;

void fake_host_reset(void) {
    received_length = 0U;
    received_offset = 0U;
    sent_length = 0U;
    sent[0] = '\0';
    write_accepted = true;
    port_closed = false;
}

void fake_host_close_port(void) {
    port_closed = true;
}

bool host_port_was_closed(void) {
    const bool was_closed = port_closed;
    port_closed = false;
    return was_closed;
}

void fake_host_receive(const char *text) {
    const size_t length = strlen(text);
    if (length <= (sizeof received - received_length)) {
        memcpy(&received[received_length], text, length);
        received_length += length;
    }
}

void fake_host_set_write_accepted(bool accepted) {
    write_accepted = accepted;
}

const char *fake_host_sent(void) {
    return sent;
}

size_t host_port_read(uint8_t *buffer, size_t capacity) {
    size_t length = received_length - received_offset;
    if (length > capacity) {
        length = capacity;
    }
    memcpy(buffer, &received[received_offset], length);
    received_offset += length;
    return length;
}

bool host_port_write(const uint8_t *data, size_t length) {
    if (!write_accepted || (length >= (sizeof sent - sent_length))) {
        return false;
    }
    memcpy(&sent[sent_length], data, length);
    sent_length += length;
    sent[sent_length] = '\0';
    return true;
}
