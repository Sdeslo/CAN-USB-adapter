#ifndef HOST_PORT_H
#define HOST_PORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define HOST_PORT_WRITE_MAX_BYTES (512U)

size_t host_port_read(uint8_t *buffer, size_t capacity);

/* True once each time the PC closes the port. */
bool host_port_was_closed(void);

/* Takes all `length` bytes for sending, or none. */
bool host_port_write(const uint8_t *data, size_t length);

#endif
