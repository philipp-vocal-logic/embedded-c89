#include "app/app_log.h"

#if APP_LOG_LEVEL > APP_LOG_LEVEL_OFF
#include "hal/hal_tick.h"

static dlt_logger *active_logger = HAL_NULL;

static void dispatch_log(
    dlt_severity severity, hal_u32 message_id, const hal_i32 *arguments, hal_u8 argument_count)
{
    if (active_logger != HAL_NULL)
    {
        (void)dlt_logger_log(
            active_logger, severity, hal_tick_now_ms(), message_id, arguments, argument_count);
    }
}

void app_log_bind(dlt_logger *logger)
{
    active_logger = logger;
}

void app_log_write_0(dlt_severity severity, hal_u32 message_id)
{
    dispatch_log(severity, message_id, HAL_NULL, 0U);
}

void app_log_write_1(dlt_severity severity, hal_u32 message_id, hal_i32 first)
{
    hal_i32 arguments[1];
    arguments[0] = first;
    dispatch_log(severity, message_id, arguments, 1U);
}

void app_log_write_2(dlt_severity severity, hal_u32 message_id, hal_i32 first, hal_i32 second)
{
    hal_i32 arguments[2];
    arguments[0] = first;
    arguments[1] = second;
    dispatch_log(severity, message_id, arguments, 2U);
}
#endif
