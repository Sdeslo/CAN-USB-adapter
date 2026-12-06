#ifndef APP_H
#define APP_H

/* Call once after the hardware is initialised. */
void app_init(void);

/* Call repeatedly from the main loop; it must return quickly. */
void app_step(void);

#endif
