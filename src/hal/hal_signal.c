#include "hal/hal_signal.h"

static hal_bool to_physical(const hal_signal *signal, hal_bool active)
{
    hal_bool high = active;
    if (signal->active_high == HAL_FALSE)
    {
        high = (active == HAL_FALSE) ? HAL_TRUE : HAL_FALSE;
    }
    return high;
}

hal_status hal_signal_configure(const hal_signal *signal)
{
    hal_status status = HAL_ERR_ARG;
    if (signal != HAL_NULL)
    {
        status = hal_gpio_configure(signal->pin, signal->dir, signal->pull);
    }
    return status;
}

hal_status hal_signal_set(const hal_signal *signal, hal_bool active)
{
    hal_status status = HAL_ERR_ARG;
    if ((signal != HAL_NULL) && (signal->dir == HAL_DIR_OUT))
    {
        status = hal_gpio_write(signal->pin, to_physical(signal, active));
    }
    return status;
}

hal_status hal_signal_get(const hal_signal *signal, hal_bool *active)
{
    hal_status status = HAL_ERR_ARG;
    hal_bool high = HAL_FALSE;
    if ((signal != HAL_NULL) && (active != HAL_NULL))
    {
        status = hal_gpio_read(signal->pin, &high);
        if (status == HAL_OK)
        {
            *active = to_physical(signal, high);
        }
    }
    return status;
}
