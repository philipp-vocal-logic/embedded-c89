/* Application tasks. Pure logic on hal_signal; never touches ports or wiring. */
#ifndef APP_H
#define APP_H

#include "hal/hal_signal.h"
#include "service/dlt_rpc.h"

/* Unified millisecond timing for button sampling and debounce window. */
#define APP_BUTTON_PERIOD_MS 10U
#define APP_DEBOUNCE_MS 30U
#define APP_DEBOUNCE_SAMPLES (APP_DEBOUNCE_MS / APP_BUTTON_PERIOD_MS)

/* DLT message identifiers for internal application state and fault tracing. */
#define APP_TRACE_HEARTBEAT_INIT 0x0101U
#define APP_TRACE_HEARTBEAT_STATE 0x0102U
#define APP_TRACE_HEARTBEAT_FAULT 0x0103U
#define APP_TRACE_BUTTON_INIT 0x0201U
#define APP_TRACE_BUTTON_STATE 0x0202U
#define APP_TRACE_BUTTON_FAULT 0x0203U

/* DLT RPC manual control flag identifiers consumed on scheduled task runs. */
#define APP_RPC_FLAG_HEARTBEAT 0U
#define APP_RPC_FLAG_BUTTON 1U

/* heartbeat: toggles the status LED on every run. */
hal_status app_heartbeat_init(const hal_signal *led);
void app_heartbeat_trace(dlt_logger *logger);
void app_heartbeat_control(dlt_rpc *rpc);
void app_heartbeat_run(void);
hal_u32 app_heartbeat_errors(void);

/* button: debounces the button and mirrors the stable level onto the LED. */
hal_status app_button_init(const hal_signal *button, const hal_signal *led);
void app_button_trace(dlt_logger *logger);
void app_button_control(dlt_rpc *rpc);
void app_button_run(void);
hal_status app_button_state(hal_bool *pressed_out);
hal_u32 app_button_errors(void);

#endif /* APP_H */
