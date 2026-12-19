#ifndef FAKES_H
#define FAKES_H

#include <stdbool.h>
#include <stddef.h>

/* Fake PC link: the test chooses what arrives and whether sending works. */
void fake_host_reset(void);
void fake_host_receive(const char *text);
void fake_host_set_write_accepted(bool accepted);

/* Everything the code under test has sent since the last reset. */
const char *fake_host_sent(void);

#endif
