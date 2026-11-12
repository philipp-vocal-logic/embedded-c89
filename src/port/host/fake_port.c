#include "hal/hal_gpio.h"
#include "hal/hal_tick.h"
#include "port/fake_port.h"

static hal_bool fake_configured[HAL_GPIO_PIN_COUNT];
static hal_dir fake_dir[HAL_GPIO_PIN_COUNT];
static hal_pull fake_pull[HAL_GPIO_PIN_COUNT];
static hal_bool fake_level[HAL_GPIO_PIN_COUNT];
static hal_bool fake_fault[HAL_GPIO_PIN_COUNT];
static hal_u32 fake_now_us = 0U;

static hal_bool is_usable(hal_u8 pin)
{
    return ((pin < HAL_GPIO_PIN_COUNT) && (fake_fault[pin] == HAL_FALSE)) ? HAL_TRUE : HAL_FALSE;
}

void fake_port_reset(void)
{
    hal_u8 pin;
    for (pin = 0U; pin < HAL_GPIO_PIN_COUNT; pin++)
    {
        fake_configured[pin] = HAL_FALSE;
        fake_dir[pin] = HAL_DIR_IN;
        fake_pull[pin] = HAL_PULL_NONE;
        fake_level[pin] = HAL_FALSE;
        fake_fault[pin] = HAL_FALSE;
    }
    hal_tick_init();
}

void fake_port_set_input(hal_u8 pin, hal_bool high)
{
    if (pin < HAL_GPIO_PIN_COUNT)
    {
        fake_level[pin] = high;
    }
}

void fake_port_set_fault(hal_u8 pin, hal_bool faulty)
{
    if (pin < HAL_GPIO_PIN_COUNT)
    {
        fake_fault[pin] = faulty;
    }
}

hal_bool fake_port_output(hal_u8 pin)
{
    return (pin < HAL_GPIO_PIN_COUNT) ? fake_level[pin] : HAL_FALSE;
}

hal_bool fake_port_is_configured(hal_u8 pin)
{
    return (pin < HAL_GPIO_PIN_COUNT) ? fake_configured[pin] : HAL_FALSE;
}

hal_pull fake_port_pull(hal_u8 pin)
{
    return (pin < HAL_GPIO_PIN_COUNT) ? fake_pull[pin] : HAL_PULL_NONE;
}

void fake_port_set_tick(hal_u32 now_ms)
{
    fake_now_us = now_ms * HAL_US_PER_MS;
}

void fake_port_set_tick_us(hal_u32 now_us)
{
    fake_now_us = now_us;
}

hal_status hal_gpio_configure(hal_u8 pin, hal_dir dir, hal_pull pull)
{
    hal_status status = HAL_ERR_PIN;
    if (is_usable(pin) == HAL_TRUE)
    {
        fake_configured[pin] = HAL_TRUE;
        fake_dir[pin] = dir;
        fake_pull[pin] = pull;
        status = HAL_OK;
    }
    return status;
}

hal_status hal_gpio_write(hal_u8 pin, hal_bool high)
{
    hal_status status = HAL_ERR_PIN;
    if ((is_usable(pin) == HAL_TRUE) && (fake_configured[pin] == HAL_TRUE) &&
        (fake_dir[pin] == HAL_DIR_OUT))
    {
        fake_level[pin] = high;
        status = HAL_OK;
    }
    return status;
}

hal_status hal_gpio_read(hal_u8 pin, hal_bool *high)
{
    hal_status status = HAL_ERR_PIN;
    if (high == HAL_NULL)
    {
        status = HAL_ERR_ARG;
    }
    else if ((is_usable(pin) == HAL_TRUE) && (fake_configured[pin] == HAL_TRUE))
    {
        *high = fake_level[pin];
        status = HAL_OK;
    }
    else
    {
        /* Unusable or unconfigured pin: leave *high untouched. */
    }
    return status;
}

void hal_port_tick_init(void)
{
    fake_now_us = 0U;
}

hal_u32 hal_port_tick_us(void)
{
    return fake_now_us;
}
