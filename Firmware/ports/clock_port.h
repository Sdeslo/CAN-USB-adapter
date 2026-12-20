#ifndef CLOCK_PORT_H
#define CLOCK_PORT_H

#include <stdint.h>

/* Milliseconds since start. Wraps after about 49 days, so compare differences. */
uint32_t clock_port_now_ms(void);

#endif
