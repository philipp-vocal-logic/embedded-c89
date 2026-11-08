#include "control/moving_average.h"
#include "support/dsp_math.h"

static hal_i32 compute_window_mean(ring_queue *queue)
{
    hal_i32 mean = 0;
    hal_u8 count = ring_queue_count(queue);
    if (count <= 1U)
    {
        (void)ring_queue_peek(queue, &mean);
    }
    else
    {
        hal_u8 index;
        hal_i32 denominator = (hal_i32)count;
        hal_i32 quotient_sum = 0;
        hal_i32 remainder_sum = 0;
        for (index = 0U; index < count; index++)
        {
            hal_i32 sample = 0;
            (void)ring_queue_pop(queue, &sample);
            (void)ring_queue_push(queue, sample);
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
        status = ring_queue_init(&filter->queue, filter->window);
    }
    return status;
}

hal_status moving_average_reset(moving_average *filter)
{
    hal_status status = HAL_ERR_ARG;
    if ((filter != HAL_NULL) && (filter->window > 0U) &&
        (filter->window <= MOVING_AVERAGE_MAX_WINDOW))
    {
        status = ring_queue_clear(&filter->queue);
    }
    return status;
}

hal_status moving_average_step(moving_average *filter, hal_i32 sample, hal_i32 *filtered)
{
    hal_status status = HAL_ERR_ARG;
    if ((filter != HAL_NULL) && (filtered != HAL_NULL) && (filter->window > 0U) &&
        (filter->window <= MOVING_AVERAGE_MAX_WINDOW))
    {
        if (ring_queue_is_full(&filter->queue) == HAL_TRUE)
        {
            hal_i32 oldest = 0;
            (void)ring_queue_pop(&filter->queue, &oldest);
        }
        (void)ring_queue_push(&filter->queue, sample);
        *filtered = compute_window_mean(&filter->queue);
        status = HAL_OK;
    }
    return status;
}
