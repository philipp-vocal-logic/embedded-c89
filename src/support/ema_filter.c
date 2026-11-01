#include "support/ema_filter.h"
#include "support/dsp_math.h"

hal_status ema_filter_init(ema_filter *filter, hal_u32 alpha_q8)
{
    hal_status status = HAL_ERR_ARG;
    if (filter != HAL_NULL)
    {
        filter->alpha_q8 =
            ((alpha_q8 > 0U) && (alpha_q8 <= (hal_u32)HAL_Q8_ONE)) ? alpha_q8 : 0U;
        filter->state = 0;
        filter->seeded = HAL_FALSE;
        status = (filter->alpha_q8 > 0U) ? HAL_OK : HAL_ERR_ARG;
    }
    return status;
}

hal_status ema_filter_reset(ema_filter *filter)
{
    hal_status status = HAL_ERR_ARG;
    if ((filter != HAL_NULL) && (filter->alpha_q8 > 0U) &&
        (filter->alpha_q8 <= (hal_u32)HAL_Q8_ONE))
    {
        filter->state = 0;
        filter->seeded = HAL_FALSE;
        status = HAL_OK;
    }
    return status;
}

hal_status ema_filter_step(ema_filter *filter, hal_i32 sample, hal_i32 *filtered)
{
    hal_status status = HAL_ERR_ARG;
    if ((filter != HAL_NULL) && (filtered != HAL_NULL) && (filter->alpha_q8 > 0U) &&
        (filter->alpha_q8 <= (hal_u32)HAL_Q8_ONE))
    {
        if (filter->seeded == HAL_FALSE)
        {
            filter->state = sample;
            filter->seeded = HAL_TRUE;
        }
        else
        {
            (void)dsp_linear_interpolate_q8(
                filter->state, sample, (hal_i32)filter->alpha_q8, &filter->state);
        }
        *filtered = filter->state;
        status = HAL_OK;
    }
    return status;
}
