#ifndef FAKES_H
#define FAKES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "can_port.h"
#include "led_port.h"

void fake_host_reset(void);
void fake_host_receive(const char *text);
void fake_host_set_write_accepted(bool accepted);
void fake_host_close_port(void);

const char *fake_host_sent(void);

void fake_can_reset(void);
void fake_can_receive(const can_frame_t *frame);
void fake_can_set_send_accepted(bool accepted);
unsigned fake_can_sent_count(void);
const can_frame_t *fake_can_sent_frame(unsigned index);
bool fake_can_is_started(void);
unsigned fake_can_start_count(void);
const can_config_t *fake_can_config(void);
void fake_can_go_bus_off(void);
unsigned fake_can_rejoin_count(void);
void fake_can_set_status(const can_status_t *status);
void fake_can_set_lost_count(uint32_t count);

void fake_clock_set_ms(uint32_t now_ms);

led_color_t fake_led_color(void);

bool fake_termination_is_enabled(void);

void fake_update_reset(void);
unsigned fake_update_restart_count(void);

#endif
