#include "app/app.h"
#include "app/app_control.h"
#include "app/app_log.h"
#include "app_internal.h"
#include "control/debounce_filter.h"

static const hal_signal *button_input = HAL_NULL;
static app_output button_output = {HAL_NULL, 0U, HAL_FALSE};
static debounce_filter button_filter;
static hal_bool button_manual_pressed = HAL_FALSE;

hal_status app_button_init(const hal_signal *button, const hal_signal *led)
{
    hal_status status = HAL_ERR_ARG;
    button_input = HAL_NULL;
    button_manual_pressed = HAL_FALSE;
    app_output_reset(&button_output);
    (void)debounce_init(&button_filter, APP_DEBOUNCE_SAMPLES, HAL_FALSE);
    if ((button != HAL_NULL) && (button->dir == HAL_DIR_IN))
    {
        status = app_output_init(&button_output, led, APP_TRACE_BUTTON_INIT);
        if (status == HAL_OK)
        {
            button_input = button;
        }
    }
    return status;
}

static hal_bool read_manual_button(void)
{
    hal_i32 parameter = 0;
    if (app_control_take_flag(APP_RPC_FLAG_BUTTON, &parameter) == HAL_TRUE)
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
        if (app_control_is_manual() == HAL_TRUE)
        {
            *pressed_out = read_manual_button();
            status = HAL_OK;
        }
        else
        {
            button_manual_pressed = HAL_FALSE;
            status = hal_signal_get(button_input, pressed_out);
        }
    }
    return status;
}

void app_button_run(void)
{
    hal_bool pressed = HAL_FALSE;
    if (read_button_level(&pressed) != HAL_OK)
    {
        /* Unknown level: count the fault and restart debouncing. */
        (void)debounce_reset(&button_filter);
        app_output_fault(&button_output, APP_TRACE_BUTTON_FAULT);
    }
    else
    {
        hal_bool candidate_stable = HAL_FALSE;
        (void)debounce_step(&button_filter, pressed, &candidate_stable);
        if (candidate_stable != button_output.active)
        {
            app_output_write(
                &button_output, candidate_stable, APP_TRACE_BUTTON_STATE, APP_TRACE_BUTTON_FAULT);
        }
    }
}

hal_status app_button_state(hal_bool *pressed_out)
{
    hal_status status = HAL_ERR_ARG;
    if ((pressed_out != HAL_NULL) && (button_input != HAL_NULL))
    {
        *pressed_out = button_filter.stable_level;
        status = HAL_OK;
    }
    return status;
}

hal_u32 app_button_errors(void)
{
    return button_output.failures;
}
