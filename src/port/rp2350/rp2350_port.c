#include "hal/hal_gpio.h"
#include "hal/hal_tick.h"
#include "rp2350_registers.h"

static hal_u32 tick_last_us = 0U;
static hal_u32 tick_rest_us = 0U;
__attribute__((used)) static volatile hal_u32 tick_ms = 0U;

static void wait_for_bits(hal_u32 address, hal_u32 mask)
{
    hal_u32 timeout = RP2350_WAIT_TIMEOUT;
    while (((RP2350_REGISTER(address) & mask) != mask) && (timeout > 0U))
    {
        timeout--;
    }
}

static void release_reset(hal_u32 mask)
{
    RP2350_REGISTER(RP2350_RESETS_RESET + RP2350_CLEAR_ALIAS) = mask;
    wait_for_bits(RP2350_RESETS_DONE, mask);
}

/* Without this clk_ref (and clk_sys, which follows it after reset) runs from the
 * ring oscillator at a few MHz and the 1 us timer tick is far too slow. */
static void start_reference_clock(void)
{
    RP2350_REGISTER(RP2350_XOSC_STARTUP) = RP2350_XOSC_STARTUP_DELAY;
    RP2350_REGISTER(RP2350_XOSC_CONTROL) = RP2350_XOSC_ENABLE_RANGE_1_15MHZ;
    wait_for_bits(RP2350_XOSC_STATUS, RP2350_XOSC_STABLE);
    RP2350_REGISTER(RP2350_CLOCK_REFERENCE_CONTROL) = RP2350_CLOCK_REFERENCE_SOURCE_XOSC;
    wait_for_bits(RP2350_CLOCK_REFERENCE_SELECTED, RP2350_CLOCK_REFERENCE_SELECTED_XOSC);
}

static hal_u32 pin_mask(hal_u8 pin)
{
    const hal_u32 bit0 = 1U;
    return bit0 << (pin & 31U);
}

static hal_u32 pad_bits(hal_dir dir, hal_pull pull)
{
    hal_u32 bits = RP2350_PAD_SCHMITT;
    if (dir == HAL_DIR_IN)
    {
        bits |= RP2350_PAD_IE;
    }
    if (pull == HAL_PULL_UP)
    {
        bits |= RP2350_PAD_PUE;
    }
    else if (pull == HAL_PULL_DOWN)
    {
        bits |= RP2350_PAD_PDE;
    }
    else
    {
        /* HAL_PULL_NONE: no pull resistor. */
    }
    return bits;
}

hal_status hal_gpio_configure(hal_u8 pin, hal_dir dir, hal_pull pull)
{
    hal_status status = HAL_ERR_PIN;
    if (pin < RP2350_GPIO_PIN_COUNT)
    {
        const hal_u32 mask = pin_mask(pin);
        release_reset(RP2350_RESET_IO_BANK0 | RP2350_RESET_PADS_BANK0);
        RP2350_REGISTER(RP2350_PAD(pin)) = pad_bits(dir, pull);
        RP2350_REGISTER(RP2350_GPIO_CONTROL(pin)) = RP2350_FUNCSEL_SIO;
        if (dir == HAL_DIR_OUT)
        {
            RP2350_REGISTER(RP2350_SIO_GPIO_OUT_CLEAR) = mask;
            RP2350_REGISTER(RP2350_SIO_GPIO_OE_SET) = mask;
        }
        else
        {
            RP2350_REGISTER(RP2350_SIO_GPIO_OE_CLEAR) = mask;
        }
        status = HAL_OK;
    }
    return status;
}

hal_status hal_gpio_write(hal_u8 pin, hal_bool high)
{
    hal_status status = HAL_ERR_PIN;
    if (pin < RP2350_GPIO_PIN_COUNT)
    {
        if (high == HAL_FALSE)
        {
            RP2350_REGISTER(RP2350_SIO_GPIO_OUT_CLEAR) = pin_mask(pin);
        }
        else
        {
            RP2350_REGISTER(RP2350_SIO_GPIO_OUT_SET) = pin_mask(pin);
        }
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
    else if (pin < RP2350_GPIO_PIN_COUNT)
    {
        *high = ((RP2350_REGISTER(RP2350_SIO_GPIO_IN) & (pin_mask(pin))) != 0U) ? HAL_TRUE
                                                                                : HAL_FALSE;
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
    start_reference_clock();
    RP2350_REGISTER(RP2350_TICKS_TIMER0_CYCLES) = RP2350_CLOCK_REFERENCE_MHZ;
    RP2350_REGISTER(RP2350_TICKS_TIMER0_CONTROL) = RP2350_TICKS_TIMER0_ENABLE;
    release_reset(RP2350_RESET_TIMER0);
    tick_last_us = RP2350_REGISTER(RP2350_TIMER0_RAWL);
    tick_rest_us = 0U;
    tick_ms = 0U;
}

/* Accumulates microsecond deltas so the result wraps at 2^32 ms, not 2^32 us.
 * Must be called at least once per ~71 minutes (true for any polling loop). */
hal_u32 hal_tick_now_ms(void)
{
    const hal_u32 now_us = RP2350_REGISTER(RP2350_TIMER0_RAWL);
    hal_u32 next_ms = tick_ms;
    tick_rest_us += now_us - tick_last_us;
    tick_last_us = now_us;
    next_ms += tick_rest_us / HAL_US_PER_MS;
    tick_rest_us %= HAL_US_PER_MS;
    tick_ms = next_ms;
    return next_ms;
}
