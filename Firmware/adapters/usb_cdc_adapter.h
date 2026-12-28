#ifndef USB_CDC_ADAPTER_H
#define USB_CDC_ADAPTER_H

#include <stdint.h>

/* Locks the 48 MHz USB clock to the PC's start-of-frame pulses. Call once, before USB starts. */
void usb_cdc_adapter_start_clock_sync(void);

/* Hooks for USB_Device/App/usbd_cdc_if.c. All run in the USB interrupt. */
void usb_cdc_adapter_on_init(void);
void usb_cdc_adapter_on_receive(const uint8_t *data, uint32_t length);
void usb_cdc_adapter_on_line_state(uint16_t line_state);

#endif
