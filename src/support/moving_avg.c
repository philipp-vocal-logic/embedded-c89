#include "support/moving_avg.h"
#include "support/dsp_math.h"

static void clear_avg_history(moving_avg *filter)
{
    hal_u8 index;
    for (index = 0U; index < MOVING_AVG_MAX_WIN; index++)
    {
        filter->history[index] = 0;
    }
    filter->cursor = 0U;
    filter->count = 0U;
}

static hal_i32 compute_window_mean(const moving_avg *filter)
{
    hal_i32 mean;
    if (filter->count == 1U)
    {
        mean = filter->history[0];
    }
    else
    {
        hal_u8 index;
        hal_i32 denom = (hal_i32)filter->count;
        hal_i32 quot_sum = 0;
        hal_i32 rem_sum = 0;
        for (index = 0U; index < filter->count; index++)
        {
            hal_i32 sample = filter->history[index];
            quot_sum = dsp_sat_add(quot_sum, sample / denom);
            rem_sum += sample % denom;
        }
        mean = dsp_sat_add(quot_sum, rem_sum / denom);
        rem_sum = rem_sum % denom;
        if ((mean > 0) && (rem_sum < 0))
        {
            mean -= 1;
        }
        else if ((mean < 0) && (rem_sum > 0))
        {
            mean += 1;
        }
        else
        {
            /* Signs match or remainder is zero: truncation toward zero is exact. */
        }
    }
    return mean;
}

hal_status moving_avg_init(moving_avg *filter, hal_u8 window)
{
    hal_status status = HAL_ERR_ARG;
    if (filter != HAL_NULL)
    {
        filter->window = ((window > 0U) && (window <= MOVING_AVG_MAX_WIN)) ? window : 0U;
        clear_avg_history(filter);
        status = (filter->window > 0U) ? HAL_OK : HAL_ERR_ARG;
    }
    return status;
}

hal_status moving_avg_reset(moving_avg *filter)
{
    hal_status status = HAL_ERR_ARG;
    if ((filter != HAL_NULL) && (filter->window > 0U) && (filter->window <= MOVING_AVG_MAX_WIN))
    {
        clear_avg_history(filter);
        status = HAL_OK;
    }
    return status;
}

hal_status moving_avg_step(moving_avg *filter, hal_i32 sample, hal_i32 *filtered)
{
    hal_status status = HAL_ERR_ARG;
    if ((filter != HAL_NULL) && (filtered != HAL_NULL) && (filter->window > 0U) &&
        (filter->window <= MOVING_AVG_MAX_WIN))
    {
        filter->history[filter->cursor] = sample;
        filter->cursor = (hal_u8)((filter->cursor + 1U) % filter->window);
        if (filter->count < filter->window)
        {
            filter->count++;
        }
        *filtered = compute_window_mean(filter);
        status = HAL_OK;
    }
    return status;
}
