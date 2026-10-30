#include "support/signal_filter.h"
#include "support/dsp_math.h"

static void clear_avg_history(moving_avg *filter)
{
    hal_u8 index;
    for (index = 0U; index < MOVING_AVG_MAX_WIN; index++)
    {
        filter->history[index] = 0;
    }
    filter->sum = 0;
    filter->cursor = 0U;
    filter->count = 0U;
}

static hal_i32 median_of_three(hal_i32 first, hal_i32 second, hal_i32 third)
{
    hal_i32 low = (first < second) ? first : second;
    hal_i32 high = (first < second) ? second : first;
    hal_i32 mid = (third < low) ? low : third;
    return (mid > high) ? high : mid;
}

hal_status ema_filter_init(ema_filter *filter, hal_u32 alpha_q8)
{
    hal_status status = HAL_ERR_ARG;
    if (filter != HAL_NULL)
    {
        filter->alpha_q8 = ((alpha_q8 > 0U) && (alpha_q8 <= 256U)) ? alpha_q8 : 0U;
        filter->state = 0;
        filter->seeded = HAL_FALSE;
        status = (filter->alpha_q8 > 0U) ? HAL_OK : HAL_ERR_ARG;
    }
    return status;
}

hal_status ema_filter_reset(ema_filter *filter)
{
    hal_status status = HAL_ERR_ARG;
    if ((filter != HAL_NULL) && (filter->alpha_q8 > 0U) && (filter->alpha_q8 <= 256U))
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
        (filter->alpha_q8 <= 256U))
    {
        if (filter->seeded == HAL_FALSE)
        {
            filter->state = sample;
            filter->seeded = HAL_TRUE;
        }
        else
        {
            (void)dsp_lerp_q8(filter->state, sample, (hal_i32)filter->alpha_q8, &filter->state);
        }
        *filtered = filter->state;
        status = HAL_OK;
    }
    return status;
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
        filter->sum = dsp_sat_sub(filter->sum, filter->history[filter->cursor]);
        filter->sum = dsp_sat_add(filter->sum, sample);
        filter->history[filter->cursor] = sample;
        filter->cursor = (hal_u8)((filter->cursor + 1U) % filter->window);
        if (filter->count < filter->window)
        {
            filter->count++;
        }
        *filtered = filter->sum / (hal_i32)filter->count;
        status = HAL_OK;
    }
    return status;
}

hal_status median3_init(median3_filter *filter)
{
    hal_status status = HAL_ERR_ARG;
    if (filter != HAL_NULL)
    {
        filter->prev_two[0] = 0;
        filter->prev_two[1] = 0;
        filter->count = 0U;
        status = HAL_OK;
    }
    return status;
}

hal_status median3_step(median3_filter *filter, hal_i32 sample, hal_i32 *filtered)
{
    hal_status status = HAL_ERR_ARG;
    if ((filter != HAL_NULL) && (filtered != HAL_NULL))
    {
        if (filter->count < 2U)
        {
            filter->prev_two[filter->count] = sample;
            filter->count++;
            *filtered = sample;
        }
        else
        {
            *filtered = median_of_three(filter->prev_two[0], filter->prev_two[1], sample);
            filter->prev_two[0] = filter->prev_two[1];
            filter->prev_two[1] = sample;
        }
        status = HAL_OK;
    }
    return status;
}
