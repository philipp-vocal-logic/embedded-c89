/* Target entry: wire the board, bind the application, run the scheduler. */
#include "app/app.h"
#include "app/app_log.h"
#include "hal/hal_tick.h"
#include "scheduler/scheduler.h"
#include "wiring/wiring.h"

#if APP_LOG_LEVEL > APP_LOG_LEVEL_OFF
#include "app/app_control.h"

__attribute__((used)) static dlt_ringbuffer trace_ringbuffer;
__attribute__((used)) static dlt_ringbuffer rpc_ringbuffer;
static dlt_logger trace_logger;
static dlt_rpc trace_rpc;

static hal_bool init_ringbuffers(void)
{
    return ((dlt_ringbuffer_init(&trace_ringbuffer, DLT_RINGBUFFER_MAX_SLOTS) == HAL_OK) &&
            (dlt_ringbuffer_init(&rpc_ringbuffer, DLT_RINGBUFFER_MAX_SLOTS) == HAL_OK))
               ? HAL_TRUE
               : HAL_FALSE;
}

static hal_bool start_diagnostics(void)
{
    static const hal_u8 trace_ecu_id[DLT_ID_LENGTH] = {
        (hal_u8)'E', (hal_u8)'C', (hal_u8)'U', (hal_u8)'1'};
    static const hal_u8 trace_app_id[DLT_ID_LENGTH] = {
        (hal_u8)'A', (hal_u8)'P', (hal_u8)'P', (hal_u8)'1'};
    static const hal_u8 trace_ctx_id[DLT_ID_LENGTH] = {
        (hal_u8)'S', (hal_u8)'T', (hal_u8)'A', (hal_u8)'T'};
    static const dlt_output_config trace_outputs[1] = {
        {DLT_INTERFACE_RINGBUFFER, DLT_SEVERITY_VERBOSE, HAL_NULL}};
    return ((init_ringbuffers() == HAL_TRUE) &&
            (dlt_logger_init(
                 &trace_logger,
                 trace_ecu_id,
                 trace_app_id,
                 trace_ctx_id,
                 trace_outputs,
                 1U,
                 &trace_ringbuffer) == HAL_OK) &&
            (dlt_rpc_init(&trace_rpc, &trace_logger) == HAL_OK))
               ? HAL_TRUE
               : HAL_FALSE;
}
#endif

static hal_bool start_application(void)
{
    return ((wiring_init() == HAL_OK) &&
            (app_heartbeat_init(&WIRING_LED_STATUS) == HAL_OK) &&
            (app_button_init(&WIRING_BUTTON_USER, &WIRING_LED_USER) == HAL_OK) &&
            (scheduler_init(WIRING_TASKS, WIRING_TASK_COUNT, hal_tick_now_ms()) == HAL_OK))
               ? HAL_TRUE
               : HAL_FALSE;
}

static hal_bool start(void)
{
    hal_bool started = HAL_FALSE;
    hal_tick_init();
#if APP_LOG_LEVEL > APP_LOG_LEVEL_OFF
    if (start_diagnostics() == HAL_TRUE)
    {
        app_log_bind(&trace_logger);
        app_control_bind(&trace_rpc);
        started = start_application();
    }
#else
    started = start_application();
#endif
    return started;
}

int main(void)
{
    hal_bool started = start();
    for (;;)
    {
        if (started == HAL_TRUE)
        {
            hal_u32 now_ms = hal_tick_now_ms();
#if APP_LOG_LEVEL > APP_LOG_LEVEL_OFF
            (void)dlt_rpc_poll(&trace_rpc, &rpc_ringbuffer, now_ms);
#endif
            scheduler_poll(now_ms);
        }
    }
}
