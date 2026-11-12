/* Shared output state, fault counting and RPC primitives for application tasks. */
#ifndef APP_INTERNAL_H
#define APP_INTERNAL_H

#include "hal/hal_signal.h"

typedef struct
{
    const hal_signal *led;
    hal_u32 failures;
    hal_bool active;
} app_output;

void app_output_reset(app_output *output);
hal_status app_output_init(app_output *output, const hal_signal *led, hal_u32 init_message_id);
void app_output_write(
    app_output *output, hal_bool active, hal_u32 state_message_id, hal_u32 fault_message_id);
void app_output_fault(app_output *output, hal_u32 fault_message_id);
hal_bool app_control_is_manual(void);
hal_bool app_control_take_flag(hal_u8 flag_id, hal_i32 *parameter_out);

#endif /* APP_INTERNAL_H */
