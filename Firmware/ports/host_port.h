#ifndef HOST_PORT_H
#define HOST_PORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The link to the PC. Neither function blocks. */

#define HOST_PORT_WRITE_MAX_BYTES (512U)

/* Copies up to `capacity` received bytes into `buffer` and returns how many; 0 if none waiting. */
size_t host_port_read(uint8_t *buffer, size_t capacity);

/* Takes all `length` bytes for sending, or none. False if the link is busy or not connected, or if
 * `length` exceeds HOST_PORT_WRITE_MAX_BYTES. */
bool host_port_write(const uint8_t *data, size_t length);

#endif
