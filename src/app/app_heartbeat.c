#include "app/app.h"

static const hal_signal *heartbeat_led = HAL_NULL;
static hal_bool heartbeat_on = HAL_FALSE;
static hal_u32 heartbeat_failures = 0U;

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
        }
    }
    return status;
}

void app_heartbeat_run(void)
{
    hal_bool next = (heartbeat_on == HAL_FALSE) ? HAL_TRUE : HAL_FALSE;
    hal_status status = HAL_ERR_ARG;
    if (heartbeat_led != HAL_NULL)
    {
        status = hal_signal_set(heartbeat_led, next);
    }
    if (status == HAL_OK)
    {
        heartbeat_on = next;
    }
    else
    {
        heartbeat_failures++;
    }
}

hal_u32 app_heartbeat_errors(void)
{
    return heartbeat_failures;
}
