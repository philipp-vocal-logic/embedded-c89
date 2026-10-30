#include "app/app.h"

static const hal_signal *button_input = HAL_NULL;
static const hal_signal *button_led = HAL_NULL;
static hal_bool button_candidate = HAL_FALSE;
static hal_bool button_stable = HAL_FALSE;
static hal_u8 button_samples = 0U;
static hal_u32 button_failures = 0U;

hal_status app_button_init(const hal_signal *button, const hal_signal *led)
{
    hal_status status = HAL_ERR_ARG;
    button_input = HAL_NULL;
    button_led = HAL_NULL;
    button_candidate = HAL_FALSE;
    button_stable = HAL_FALSE;
    button_samples = 0U;
    button_failures = 0U;
    if ((button != HAL_NULL) && (led != HAL_NULL))
    {
        status = hal_signal_set(led, HAL_FALSE);
        if (status == HAL_OK)
        {
            button_input = button;
            button_led = led;
        }
    }
    return status;
}

static void accept_sample(hal_bool pressed)
{
    if (pressed != button_candidate)
    {
        button_candidate = pressed;
        button_samples = 1U;
    }
    else if (button_samples < APP_DEBOUNCE_SAMPLES)
    {
        button_samples++;
    }
    else
    {
        /* Saturated: keep the count bounded. */
    }
}

static void apply_stable(void)
{
    if ((button_samples >= APP_DEBOUNCE_SAMPLES) && (button_candidate != button_stable))
    {
        if (hal_signal_set(button_led, button_candidate) == HAL_OK)
        {
            button_stable = button_candidate;
        }
        else
        {
            button_failures++;
        }
    }
}

void app_button_run(void)
{
    hal_bool pressed = HAL_FALSE;
    if (button_input == HAL_NULL)
    {
        button_failures++;
    }
    else if (hal_signal_get(button_input, &pressed) != HAL_OK)
    {
        /* Unknown level: count the fault and restart debouncing. */
        button_failures++;
        button_samples = 0U;
    }
    else
    {
        accept_sample(pressed);
        apply_stable();
    }
}

hal_u32 app_button_errors(void)
{
    return button_failures;
}
