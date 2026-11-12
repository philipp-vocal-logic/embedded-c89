#include "hal/hal_gpio.h"
#include "hal/hal_tick.h"
#include "esp32c6_registers.h"

static hal_u32 tick_last_us = 0U;
static hal_u32 tick_rest_us = 0U;
__attribute__((used)) static volatile hal_u32 tick_ms = 0U;

static void write_protected(hal_u32 protect_address, hal_u32 target_address, hal_u32 word)
{
    ESP32C6_REGISTER(protect_address) = ESP32C6_WDT_WRITE_KEY;
    ESP32C6_REGISTER(target_address) = word;
    ESP32C6_REGISTER(protect_address) = 0U;
}

/* The ROM leaves the boot watchdogs armed after reset; disable them for bare-metal runs. */
static void disable_watchdogs(void)
{
    const hal_u32 swd = ESP32C6_REGISTER(ESP32C6_LP_WDT_SWD_CONFIG) | ESP32C6_LP_WDT_SWD_DISABLE;
    write_protected(ESP32C6_TIMG0_WDT_PROTECT, ESP32C6_TIMG0_WDT_CONFIG0, 0U);
    write_protected(ESP32C6_TIMG1_WDT_PROTECT, ESP32C6_TIMG1_WDT_CONFIG0, 0U);
    write_protected(ESP32C6_LP_WDT_PROTECT, ESP32C6_LP_WDT_CONFIG0, 0U);
    write_protected(ESP32C6_LP_WDT_SWD_PROTECT, ESP32C6_LP_WDT_SWD_CONFIG, swd);
}

static hal_u32 snapshot_timer_us(void)
{
    hal_u32 timeout = ESP32C6_WAIT_TIMEOUT;
    hal_u32 low;
    hal_u32 high;
    ESP32C6_REGISTER(ESP32C6_SYSTIMER_UNIT0_COMMAND) = ESP32C6_SYSTIMER_UNIT0_READY;
    ESP32C6_REGISTER(ESP32C6_SYSTIMER_UNIT0_COMMAND) = ESP32C6_SYSTIMER_UNIT0_UPDATE;
    while (((ESP32C6_REGISTER(ESP32C6_SYSTIMER_UNIT0_COMMAND) & ESP32C6_SYSTIMER_UNIT0_READY) ==
            0U) &&
           (timeout > 0U))
    {
        timeout--;
    }
    low = ESP32C6_REGISTER(ESP32C6_SYSTIMER_UNIT0_LOW);
    high = ESP32C6_REGISTER(ESP32C6_SYSTIMER_UNIT0_HIGH);
    return (low >> ESP32C6_SYSTIMER_US_SHIFT) | (high << ESP32C6_SYSTIMER_HIGH_SHIFT);
}

/* Require two identical snapshots so an asynchronous latch transition cannot corrupt the tick. */
static hal_u32 read_timer_us(void)
{
    hal_u32 retries = ESP32C6_WAIT_TIMEOUT;
    hal_u32 first = snapshot_timer_us();
    hal_u32 second = snapshot_timer_us();
    while ((second != first) && (retries > 0U))
    {
        first = second;
        second = snapshot_timer_us();
        retries--;
    }
    return second;
}

static hal_u32 pin_mask(hal_u8 pin)
{
    const hal_u32 bit0 = 1U;
    return bit0 << (pin & 31U);
}

static hal_u32 pad_bits(hal_dir dir, hal_pull pull)
{
    const hal_u32 base = ESP32C6_IO_MUX_FUNCTION_GPIO | ESP32C6_IO_MUX_DRIVE_DEFAULT;
    const hal_u32 input = (dir == HAL_DIR_IN) ? ESP32C6_IO_MUX_INPUT_ENABLE : (hal_u32)0U;
    const hal_u32 down = (pull == HAL_PULL_DOWN) ? ESP32C6_IO_MUX_PULL_DOWN : (hal_u32)0U;
    const hal_u32 pull_mask = (pull == HAL_PULL_UP) ? ESP32C6_IO_MUX_PULL_UP : down;
    return base | input | pull_mask;
}

hal_status hal_gpio_configure(hal_u8 pin, hal_dir dir, hal_pull pull)
{
    hal_status status = HAL_ERR_PIN;
    if (pin < ESP32C6_GPIO_PIN_COUNT)
    {
        const hal_u32 mask = pin_mask(pin);
        ESP32C6_REGISTER(ESP32C6_IO_MUX_PAD(pin)) = pad_bits(dir, pull);
        if (dir == HAL_DIR_OUT)
        {
            ESP32C6_REGISTER(ESP32C6_GPIO_OUT_SELECT(pin)) = ESP32C6_GPIO_SIMPLE_OUTPUT;
            ESP32C6_REGISTER(ESP32C6_GPIO_OUT_CLEAR) = mask;
            ESP32C6_REGISTER(ESP32C6_GPIO_ENABLE_SET) = mask;
        }
        else
        {
            ESP32C6_REGISTER(ESP32C6_GPIO_ENABLE_CLEAR) = mask;
        }
        status = HAL_OK;
    }
    return status;
}

hal_status hal_gpio_write(hal_u8 pin, hal_bool high)
{
    hal_status status = HAL_ERR_PIN;
    if (pin < ESP32C6_GPIO_PIN_COUNT)
    {
        const hal_u32 address = (high == HAL_FALSE) ? ESP32C6_GPIO_OUT_CLEAR : ESP32C6_GPIO_OUT_SET;
        ESP32C6_REGISTER(address) = pin_mask(pin);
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
    else if (pin < ESP32C6_GPIO_PIN_COUNT)
    {
        *high = ((ESP32C6_REGISTER(ESP32C6_GPIO_IN) & (pin_mask(pin))) != 0U) ? HAL_TRUE : HAL_FALSE;
        status = HAL_OK;
    }
    else
    {
        /* Invalid pin: leave *high untouched. */
    }
    return status;
}

void hal_tick_init(void)
{
    disable_watchdogs();
    ESP32C6_REGISTER(ESP32C6_SYSTIMER_CONFIG) |= ESP32C6_SYSTIMER_UNIT0_WORK_ENABLE;
    tick_last_us = read_timer_us();
    tick_rest_us = 0U;
    tick_ms = 0U;
}

hal_u32 hal_tick_now_ms(void)
{
    const hal_u32 now_us = read_timer_us();
    hal_u32 next_ms = tick_ms;
    tick_rest_us += now_us - tick_last_us;
    tick_last_us = now_us;
    next_ms += tick_rest_us / HAL_US_PER_MS;
    tick_rest_us %= HAL_US_PER_MS;
    tick_ms = next_ms;
    return next_ms;
}
