/* Target entry: wire the board, bind the application, run the scheduler. */
#include "app/app.h"
#include "hal/hal_tick.h"
#include "scheduler/scheduler.h"
#include "wiring/wiring.h"

__attribute__((used)) static dlt_ringbuffer trace_ringbuffer;
__attribute__((used)) static dlt_ringbuffer rpc_ringbuffer;
static dlt_logger trace_logger;
static dlt_rpc trace_rpc;

static hal_bool start_tracing(void)
{
    static const hal_u8 trace_ecu_id[DLT_ID_LENGTH] = {
        (hal_u8)'E', (hal_u8)'C', (hal_u8)'U', (hal_u8)'1'};
    static const hal_u8 trace_app_id[DLT_ID_LENGTH] = {
        (hal_u8)'A', (hal_u8)'P', (hal_u8)'P', (hal_u8)'1'};
    static const hal_u8 trace_ctx_id[DLT_ID_LENGTH] = {
        (hal_u8)'S', (hal_u8)'T', (hal_u8)'A', (hal_u8)'T'};
    static const dlt_output_config trace_outputs[1] = {
        {DLT_INTERFACE_RINGBUFFER, DLT_SEVERITY_VERBOSE, HAL_NULL}};
    return ((dlt_ringbuffer_init(&trace_ringbuffer, DLT_RINGBUFFER_MAX_SLOTS) == HAL_OK) &&
            (dlt_ringbuffer_init(&rpc_ringbuffer, DLT_RINGBUFFER_MAX_SLOTS) == HAL_OK) &&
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

static hal_bool start(void)
{
    hal_bool started = HAL_FALSE;
    hal_tick_init();
    if (start_tracing() == HAL_TRUE)
    {
        app_heartbeat_trace(&trace_logger);
        app_button_trace(&trace_logger);
        app_heartbeat_control(&trace_rpc);
        app_button_control(&trace_rpc);
        if ((wiring_init() == HAL_OK) && (app_heartbeat_init(&WIRING_LED_STATUS) == HAL_OK) &&
            (app_button_init(&WIRING_BUTTON_USER, &WIRING_LED_USER) == HAL_OK) &&
            (dlt_ringbuffer_count(&trace_ringbuffer) > 0U) &&
            (scheduler_init(WIRING_TASKS, WIRING_TASK_COUNT, hal_tick_now_ms()) == HAL_OK))
        {
            started = HAL_TRUE;
        }
    }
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
            (void)dlt_rpc_poll(&trace_rpc, &rpc_ringbuffer, now_ms);
            scheduler_poll(now_ms);
        }
    }
}
