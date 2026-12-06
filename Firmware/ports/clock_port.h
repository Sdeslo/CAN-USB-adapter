#ifndef CLOCK_PORT_H
#define CLOCK_PORT_H

#include <stdint.h>

/* Milliseconds since start-up. The value wraps to 0 after 2^32 ms (about 49.7 days). */
uint32_t clock_port_now_ms(void);

#endif
