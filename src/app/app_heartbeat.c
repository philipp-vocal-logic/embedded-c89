#include "app/app.h"
#include "hal/hal_tick.h"

static const hal_signal *heartbeat_led = HAL_NULL;
static dlt_logger *heartbeat_logger = HAL_NULL;
static dlt_rpc *heartbeat_rpc = HAL_NULL;
static hal_bool heartbeat_on = HAL_FALSE;
static hal_u32 heartbeat_failures = 0U;

static void log_heartbeat_event(dlt_severity severity, hal_u32 message_id, hal_i32 argument)
{
    if (heartbeat_logger != HAL_NULL)
    {
        hal_i32 arguments[1];
        arguments[0] = argument;
        (void)dlt_logger_log(
            heartbeat_logger, severity, hal_tick_now_ms(), message_id, arguments, 1U);
    }
}

static hal_bool next_heartbeat_state(hal_bool *next_out)
{
    hal_bool should_step = HAL_TRUE;
    if (dlt_rpc_mode(heartbeat_rpc) == DLT_MODE_MANUAL)
    {
        hal_i32 parameter = 0;
        should_step = dlt_rpc_take_flag(heartbeat_rpc, APP_RPC_FLAG_HEARTBEAT, &parameter);
        *next_out = (parameter != 0) ? HAL_TRUE : HAL_FALSE;
    }
    else
    {
        *next_out = (heartbeat_on == HAL_FALSE) ? HAL_TRUE : HAL_FALSE;
    }
    return should_step;
}

void app_heartbeat_trace(dlt_logger *logger)
{
    heartbeat_logger = logger;
}

void app_heartbeat_control(dlt_rpc *rpc)
{
    heartbeat_rpc = rpc;
}

hal_status app_heartbeat_init(const hal_signal *led)
{
    hal_status status = HAL_ERR_ARG;
    heartbeat_led = HAL_NULL;
    heartbeat_on = HAL_FALSE;
    heartbeat_failures = 0U;
    if (led != HAL_NULL)
    {
        status = hal_signal_set(led, HAL_FALSE);
        if (status == HAL_OK)
        {
            heartbeat_led = led;
            log_heartbeat_event(DLT_SEVERITY_INFO, APP_TRACE_HEARTBEAT_INIT, 0);
        }
    }
    return status;
}

void app_heartbeat_run(void)
{
    hal_bool next = HAL_FALSE;
    if (next_heartbeat_state(&next) == HAL_TRUE)
    {
        hal_status status = HAL_ERR_ARG;
        if (heartbeat_led != HAL_NULL)
        {
            status = hal_signal_set(heartbeat_led, next);
        }
        if (status == HAL_OK)
        {
            heartbeat_on = next;
            log_heartbeat_event(
                DLT_SEVERITY_INFO, APP_TRACE_HEARTBEAT_STATE, (hal_i32)heartbeat_on);
        }
        else
        {
            heartbeat_failures++;
            log_heartbeat_event(
                DLT_SEVERITY_ERROR, APP_TRACE_HEARTBEAT_FAULT, (hal_i32)heartbeat_failures);
        }
    }
}

hal_u32 app_heartbeat_errors(void)
{
    return heartbeat_failures;
}
