/* Application tasks. Pure logic on hal_signal; never touches ports or wiring. */
#ifndef APP_H
#define APP_H

#include "hal/hal_signal.h"

/* Unified millisecond timing for button sampling and debounce window. */
#define APP_BUTTON_PERIOD_MS 10U
#define APP_DEBOUNCE_MS 30U
#define APP_DEBOUNCE_SAMPLES (APP_DEBOUNCE_MS / APP_BUTTON_PERIOD_MS)

/* heartbeat: toggles the status LED on every run. */
hal_status app_heartbeat_init(const hal_signal *led);
void app_heartbeat_run(void);
hal_u32 app_heartbeat_errors(void);

/* button: debounces the button and mirrors the stable level onto the LED. */
hal_status app_button_init(const hal_signal *button, const hal_signal *led);
void app_button_run(void);
hal_status app_button_state(hal_bool *pressed_out);
hal_u32 app_button_errors(void);

#endif /* APP_H */
