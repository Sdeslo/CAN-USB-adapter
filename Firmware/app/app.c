#include "app.h"

#include <stddef.h>
#include <stdint.h>

#include "host_port.h"

#define ECHO_CHUNK_BYTES (64U)

/* Temporary: sends back what the PC sends, to prove the USB link before there is a protocol. */
static uint8_t echo_chunk[ECHO_CHUNK_BYTES];
static size_t echo_length; /* bytes read but not yet accepted for sending */

void app_init(void) {
    echo_length = 0U;
}

void app_step(void) {
    if (echo_length == 0U) {
        echo_length = host_port_read(echo_chunk, sizeof echo_chunk);
    }
    if ((echo_length > 0U) && host_port_write(echo_chunk, echo_length)) {
        echo_length = 0U;
    }
}
