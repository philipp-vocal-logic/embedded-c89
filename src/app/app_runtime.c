#include "app_internal.h"
#include "app/app_control.h"
#include "app/app_log.h"

static dlt_rpc *active_rpc = HAL_NULL;

void app_control_bind(dlt_rpc *rpc)
{
    active_rpc = rpc;
}

hal_bool app_control_is_manual(void)
{
    return (dlt_rpc_mode(active_rpc) == DLT_MODE_MANUAL) ? HAL_TRUE : HAL_FALSE;
}

hal_bool app_control_take_flag(hal_u8 flag_id, hal_i32 *parameter_out)
{
    return dlt_rpc_take_flag(active_rpc, flag_id, parameter_out);
}

void app_output_reset(app_output *output)
{
    output->led = HAL_NULL;
    output->failures = 0U;
    output->active = HAL_FALSE;
}

hal_status app_output_init(app_output *output, const hal_signal *led, hal_u32 init_message_id)
{
    hal_status status = hal_signal_set(led, HAL_FALSE);
#if APP_LOG_LEVEL < APP_LOG_LEVEL_INFO
    (void)init_message_id;
#endif
    app_output_reset(output);
    if (status == HAL_OK)
    {
        output->led = led;
        APP_LOG_INFO_0(init_message_id);
    }
    return status;
}

void app_output_fault(app_output *output, hal_u32 fault_message_id)
{
#if APP_LOG_LEVEL < APP_LOG_LEVEL_ERROR
    (void)fault_message_id;
#endif
    output->failures++;
    APP_LOG_ERROR_1(fault_message_id, (hal_i32)output->failures);
}

void app_output_write(
    app_output *output, hal_bool active, hal_u32 state_message_id, hal_u32 fault_message_id)
{
#if APP_LOG_LEVEL < APP_LOG_LEVEL_INFO
    (void)state_message_id;
#endif
    if (hal_signal_set(output->led, active) == HAL_OK)
    {
        output->active = active;
        APP_LOG_INFO_1(state_message_id, (hal_i32)active);
    }
    else
    {
        app_output_fault(output, fault_message_id);
    }
}
