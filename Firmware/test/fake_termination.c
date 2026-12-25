#include "fakes.h"
#include "termination_port.h"

static bool current_is_enabled;

bool fake_termination_is_enabled(void) {
    return current_is_enabled;
}

void termination_port_set(bool is_enabled) {
    current_is_enabled = is_enabled;
}
