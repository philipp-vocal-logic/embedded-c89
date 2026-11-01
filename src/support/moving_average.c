#include "support/moving_average.h"
#include "support/dsp_math.h"

static void clear_average_history(moving_average *filter)
{
    hal_u8 index;
    for (index = 0U; index < MOVING_AVERAGE_MAX_WINDOW; index++)
    {
        filter->history[index] = 0;
    }
    filter->cursor = 0U;
    filter->count = 0U;
}

static hal_i32 compute_window_mean(const moving_average *filter)
{
    hal_i32 mean;
    if (filter->count == 1U)
    {
        mean = filter->history[0];
    }
    else
    {
        hal_u8 index;
        hal_i32 denominator = (hal_i32)filter->count;
        hal_i32 quotient_sum = 0;
        hal_i32 remainder_sum = 0;
        for (index = 0U; index < filter->count; index++)
        {
            hal_i32 sample = filter->history[index];
            quotient_sum = dsp_saturating_add(quotient_sum, sample / denominator);
            remainder_sum += sample % denominator;
        }
        mean = dsp_saturating_add(quotient_sum, remainder_sum / denominator);
        remainder_sum = remainder_sum % denominator;
        if ((mean > 0) && (remainder_sum < 0))
        {
            mean -= 1;
        }
        else if ((mean < 0) && (remainder_sum > 0))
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

hal_status moving_average_init(moving_average *filter, hal_u8 window)
{
    hal_status status = HAL_ERR_ARG;
    if (filter != HAL_NULL)
    {
        filter->window = ((window > 0U) && (window <= MOVING_AVERAGE_MAX_WINDOW)) ? window : 0U;
        clear_average_history(filter);
        status = (filter->window > 0U) ? HAL_OK : HAL_ERR_ARG;
    }
    return status;
}

hal_status moving_average_reset(moving_average *filter)
{
    hal_status status = HAL_ERR_ARG;
    if ((filter != HAL_NULL) && (filter->window > 0U) &&
        (filter->window <= MOVING_AVERAGE_MAX_WINDOW))
    {
        clear_average_history(filter);
        status = HAL_OK;
    }
    return status;
}

hal_status moving_average_step(moving_average *filter, hal_i32 sample, hal_i32 *filtered)
{
    hal_status status = HAL_ERR_ARG;
    if ((filter != HAL_NULL) && (filtered != HAL_NULL) && (filter->window > 0U) &&
        (filter->window <= MOVING_AVERAGE_MAX_WINDOW))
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
