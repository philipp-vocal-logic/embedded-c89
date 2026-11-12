#include "app/app.h"
#include "app/app_control.h"
#include "app/app_log.h"
#include "app_internal.h"

static app_output heartbeat_output = {HAL_NULL, 0U, HAL_FALSE};

hal_status app_heartbeat_init(const hal_signal *led)
{
    return app_output_init(&heartbeat_output, led, APP_TRACE_HEARTBEAT_INIT);
}

void app_heartbeat_run(void)
{
    hal_bool next = (heartbeat_output.active == HAL_FALSE) ? HAL_TRUE : HAL_FALSE;
    hal_bool should_step = HAL_TRUE;
    if (app_control_is_manual() == HAL_TRUE)
    {
        hal_i32 parameter = 0;
        should_step = app_control_take_flag(APP_RPC_FLAG_HEARTBEAT, &parameter);
        next = (parameter != 0) ? HAL_TRUE : HAL_FALSE;
    }
    if (should_step == HAL_TRUE)
    {
        app_output_write(
            &heartbeat_output, next, APP_TRACE_HEARTBEAT_STATE, APP_TRACE_HEARTBEAT_FAULT);
    }
}

hal_u32 app_heartbeat_errors(void)
{
    return heartbeat_output.failures;
}
