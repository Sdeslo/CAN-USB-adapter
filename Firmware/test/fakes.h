#ifndef FAKES_H
#define FAKES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "can_port.h"
#include "led_port.h"

/* Fake PC link: the test chooses what arrives and whether sending works. */
void fake_host_reset(void);
void fake_host_receive(const char *text);
void fake_host_set_write_accepted(bool accepted);

/* Everything the code under test has sent since the last reset. */
const char *fake_host_sent(void);

/* Fake CAN bus: the test chooses what arrives and whether sending works. */
void fake_can_reset(void);
void fake_can_receive(const can_frame_t *frame);
void fake_can_set_send_accepted(bool accepted);
unsigned fake_can_sent_count(void);
const can_frame_t *fake_can_sent_frame(unsigned index);
bool fake_can_is_started(void);
unsigned fake_can_start_count(void);
const can_config_t *fake_can_config(void); /* of the last start */

/* Fake clock: the test chooses what clock_port_now_ms() returns. */
void fake_clock_set_ms(uint32_t now_ms);

/* Fake status LED: the colour last set. */
led_color_t fake_led_color(void);

/* Fake termination resistor. */
bool fake_termination_is_enabled(void);

/* Fake restart into update mode: counts the requests. */
void fake_update_reset(void);
unsigned fake_update_restart_count(void);

#endif
