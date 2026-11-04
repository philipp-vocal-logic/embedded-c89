#include "app/app.h"
#include "control/debounce_filter.h"
#include "hal/hal_tick.h"

static const hal_signal *button_input = HAL_NULL;
static const hal_signal *button_led = HAL_NULL;
static dlt_logger *button_logger = HAL_NULL;
static dlt_rpc *button_rpc = HAL_NULL;
static debounce_filter button_filter;
static hal_bool button_stable = HAL_FALSE;
static hal_bool button_manual_pressed = HAL_FALSE;
static hal_u32 button_failures = 0U;

static void log_button_event(
    dlt_severity severity, hal_u32 message_id, const hal_i32 *arguments, hal_u8 count)
{
    if (button_logger != HAL_NULL)
    {
        (void)dlt_logger_log(
            button_logger, severity, hal_tick_now_ms(), message_id, arguments, count);
    }
}

static void log_button_fault(void)
{
    hal_i32 arguments[1];
    arguments[0] = (hal_i32)button_failures;
    log_button_event(DLT_SEVERITY_ERROR, APP_TRACE_BUTTON_FAULT, arguments, 1U);
}

void app_button_trace(dlt_logger *logger)
{
    button_logger = logger;
}

void app_button_control(dlt_rpc *rpc)
{
    button_rpc = rpc;
}

hal_status app_button_init(const hal_signal *button, const hal_signal *led)
{
    hal_status status = HAL_ERR_ARG;
    button_input = HAL_NULL;
    button_led = HAL_NULL;
    button_stable = HAL_FALSE;
    button_manual_pressed = HAL_FALSE;
    button_failures = 0U;
    (void)debounce_init(&button_filter, APP_DEBOUNCE_SAMPLES, HAL_FALSE);
    if ((button != HAL_NULL) && (led != HAL_NULL))
    {
        status = hal_signal_set(led, HAL_FALSE);
        if (status == HAL_OK)
        {
            hal_i32 arguments[1];
            button_input = button;
            button_led = led;
            arguments[0] = 0;
            log_button_event(DLT_SEVERITY_INFO, APP_TRACE_BUTTON_INIT, arguments, 1U);
        }
    }
    return status;
}

static hal_bool read_manual_button(void)
{
    hal_i32 parameter = 0;
    if (dlt_rpc_take_flag(button_rpc, APP_RPC_FLAG_BUTTON, &parameter) == HAL_TRUE)
    {
        button_manual_pressed = (parameter != 0) ? HAL_TRUE : HAL_FALSE;
    }
    return button_manual_pressed;
}

static hal_status read_button_level(hal_bool *pressed_out)
{
    hal_status status = HAL_ERR_ARG;
    if (button_input != HAL_NULL)
    {
        if (dlt_rpc_mode(button_rpc) == DLT_MODE_MANUAL)
        {
            *pressed_out = read_manual_button();
            status = HAL_OK;
        }
        else
        {
            status = hal_signal_get(button_input, pressed_out);
        }
    }
    return status;
}

static void apply_stable(hal_bool candidate_stable)
{
    if (candidate_stable != button_stable)
    {
        if (hal_signal_set(button_led, candidate_stable) == HAL_OK)
        {
            hal_i32 arguments[2];
            button_stable = candidate_stable;
            arguments[0] = (hal_i32)button_stable;
            arguments[1] = (hal_i32)button_filter.consecutive_samples;
            log_button_event(DLT_SEVERITY_INFO, APP_TRACE_BUTTON_STATE, arguments, 2U);
        }
        else
        {
            button_failures++;
            log_button_fault();
        }
    }
}

void app_button_run(void)
{
    hal_bool pressed = HAL_FALSE;
    if (read_button_level(&pressed) != HAL_OK)
    {
        /* Unknown level: count the fault and restart debouncing. */
        button_failures++;
        (void)debounce_reset(&button_filter);
        log_button_fault();
    }
    else
    {
        hal_bool candidate_stable = HAL_FALSE;
        (void)debounce_step(&button_filter, pressed, &candidate_stable);
        apply_stable(candidate_stable);
    }
}

hal_status app_button_state(hal_bool *pressed_out)
{
    hal_status status = HAL_ERR_ARG;
    if ((pressed_out != HAL_NULL) && (button_input != HAL_NULL))
    {
        *pressed_out = button_stable;
        status = HAL_OK;
    }
    return status;
}

hal_u32 app_button_errors(void)
{
    return button_failures;
}
