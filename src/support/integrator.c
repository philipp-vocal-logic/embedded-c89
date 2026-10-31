#include "support/integrator.h"
#include "support/dsp_math.h"

hal_status integrator_init(
    integrator_state *integ,
    hal_i32 ki_q8,
    hal_u32 dt_ms,
    hal_i32 low_limit,
    hal_i32 high_limit)
{
    hal_status status = HAL_ERR_ARG;
    if (integ != HAL_NULL)
    {
        integ->configured = HAL_FALSE;
        if ((ki_q8 > 0) && (dt_ms > 0U) && (low_limit <= high_limit))
        {
            integ->ki_q8 = ki_q8;
            integ->dt_ms = dt_ms;
            integ->low_limit = low_limit;
            integ->high_limit = high_limit;
            (void)dsp_clamp(0, low_limit, high_limit, &integ->accum);
            integ->configured = HAL_TRUE;
            status = HAL_OK;
        }
    }
    return status;
}

hal_status integrator_reset(integrator_state *integ, hal_i32 initial)
{
    hal_status status = HAL_ERR_ARG;
    if ((integ != HAL_NULL) && (integ->configured == HAL_TRUE))
    {
        status = dsp_clamp(initial, integ->low_limit, integ->high_limit, &integ->accum);
    }
    return status;
}

hal_status integrator_step(
    integrator_state *integ,
    hal_i32 rate_input,
    hal_i32 *accum_out)
{
    hal_status status = HAL_ERR_ARG;
    if ((integ != HAL_NULL) && (accum_out != HAL_NULL) && (integ->configured == HAL_TRUE))
    {
        hal_i32 dt_bounded = (integ->dt_ms > (hal_u32)HAL_I32_MAX) ? HAL_I32_MAX
                                                                   : (hal_i32)integ->dt_ms;
        hal_i32 rate_dt = dsp_sat_mul(rate_input, dt_bounded);
        hal_i32 delta = dsp_mul_q8_sat(rate_dt, integ->ki_q8);
        hal_i32 next_accum = dsp_sat_add(integ->accum, delta);
        status = dsp_clamp(next_accum, integ->low_limit, integ->high_limit, &integ->accum);
        *accum_out = integ->accum;
    }
    return status;
}
