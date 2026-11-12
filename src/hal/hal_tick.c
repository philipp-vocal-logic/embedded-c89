#include "hal/hal_tick.h"

static hal_u32 tick_last_us = 0U;
static hal_u32 tick_rest_us = 0U;
__attribute__((used)) static volatile hal_u32 tick_ms = 0U;

void hal_tick_init(void)
{
    hal_port_tick_init();
    tick_last_us = hal_port_tick_us();
    tick_rest_us = 0U;
    tick_ms = 0U;
}

/* Accumulates microsecond deltas so the result wraps at 2^32 ms, not 2^32 us.
 * Must be called at least once per ~71 minutes (true for any polling loop). */
hal_u32 hal_tick_now_ms(void)
{
    const hal_u32 now_us = hal_port_tick_us();
    hal_u32 next_ms = tick_ms;
    tick_rest_us += now_us - tick_last_us;
    tick_last_us = now_us;
    next_ms += tick_rest_us / HAL_US_PER_MS;
    tick_rest_us %= HAL_US_PER_MS;
    tick_ms = next_ms;
    return next_ms;
}
