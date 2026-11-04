#include "control/integrator.h"
#include "support/dsp_math.h"

hal_status integrator_init(
    integrator_state *integrator,
    hal_i32 ki_q8,
    hal_u32 dt_ms,
    hal_i32 low_limit,
    hal_i32 high_limit)
{
    hal_status status = HAL_ERR_ARG;
    if (integrator != HAL_NULL)
    {
        integrator->configured = HAL_FALSE;
        if ((ki_q8 > 0) && (dt_ms > 0U) && (low_limit <= high_limit))
        {
            integrator->ki_q8 = ki_q8;
            integrator->dt_ms = dt_ms;
            integrator->low_limit = low_limit;
            integrator->high_limit = high_limit;
            (void)dsp_clamp(0, low_limit, high_limit, &integrator->accumulator);
            integrator->configured = HAL_TRUE;
            status = HAL_OK;
        }
    }
    return status;
}

hal_status integrator_reset(integrator_state *integrator, hal_i32 initial)
{
    hal_status status = HAL_ERR_ARG;
    if ((integrator != HAL_NULL) && (integrator->configured == HAL_TRUE))
    {
        status = dsp_clamp(
            initial, integrator->low_limit, integrator->high_limit, &integrator->accumulator);
    }
    return status;
}

hal_status integrator_step(
    integrator_state *integrator,
    hal_i32 rate_input,
    hal_i32 *accumulator_out)
{
    hal_status status = HAL_ERR_ARG;
    if ((integrator != HAL_NULL) && (accumulator_out != HAL_NULL) &&
        (integrator->configured == HAL_TRUE))
    {
        hal_u32 whole_seconds_u32 = integrator->dt_ms / HAL_MS_PER_SECOND;
        hal_u32 remainder_ms_u32 = integrator->dt_ms % HAL_MS_PER_SECOND;
        hal_i32 scaled_rate = dsp_saturating_multiply_q8(rate_input, integrator->ki_q8);
        hal_i32 whole_seconds = (hal_i32)whole_seconds_u32;
        hal_i32 remainder_ms = (hal_i32)remainder_ms_u32;
        hal_i32 whole_delta = dsp_saturating_multiply(scaled_rate, whole_seconds);
        hal_i32 remainder_delta =
            dsp_saturating_multiply(scaled_rate, remainder_ms) / (hal_i32)HAL_MS_PER_SECOND;
        hal_i32 delta = dsp_saturating_add(whole_delta, remainder_delta);
        hal_i32 next_accumulator = dsp_saturating_add(integrator->accumulator, delta);
        status = dsp_clamp(
            next_accumulator,
            integrator->low_limit,
            integrator->high_limit,
            &integrator->accumulator);
        *accumulator_out = integrator->accumulator;
    }
    return status;
}
