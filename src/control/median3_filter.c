#include "control/median3_filter.h"
#include "support/dsp_math.h"

static hal_i32 median_of_three(hal_i32 first, hal_i32 second, hal_i32 third)
{
    hal_i32 low = (first < second) ? first : second;
    hal_i32 high = (first < second) ? second : first;
    hal_i32 median = third;
    (void)dsp_clamp(third, low, high, &median);
    return median;
}

hal_status median3_init(median3_filter *filter)
{
    hal_status status = HAL_ERR_ARG;
    if (filter != HAL_NULL)
    {
        filter->previous_two[0] = 0;
        filter->previous_two[1] = 0;
        filter->count = 0U;
        filter->configured = HAL_TRUE;
        status = HAL_OK;
    }
    return status;
}

hal_status median3_reset(median3_filter *filter)
{
    hal_status status = HAL_ERR_ARG;
    if ((filter != HAL_NULL) && (filter->configured == HAL_TRUE))
    {
        filter->previous_two[0] = 0;
        filter->previous_two[1] = 0;
        filter->count = 0U;
        status = HAL_OK;
    }
    return status;
}

hal_status median3_step(median3_filter *filter, hal_i32 sample, hal_i32 *filtered)
{
    hal_status status = HAL_ERR_ARG;
    if ((filter != HAL_NULL) && (filtered != HAL_NULL) && (filter->configured == HAL_TRUE) &&
        (filter->count <= 2U))
    {
        if (filter->count < 2U)
        {
            filter->previous_two[filter->count] = sample;
            filter->count++;
            *filtered = sample;
        }
        else
        {
            *filtered = median_of_three(filter->previous_two[0], filter->previous_two[1], sample);
            filter->previous_two[0] = filter->previous_two[1];
            filter->previous_two[1] = sample;
        }
        status = HAL_OK;
    }
    return status;
}
