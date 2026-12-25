#include "fakes.h"
#include "update_port.h"

static unsigned restart_count;

void fake_update_reset(void) {
    restart_count = 0U;
}

unsigned fake_update_restart_count(void) {
    return restart_count;
}

void update_port_restart(void) {
    restart_count++;
}
