#include "control/debounce_filter.h"

hal_status debounce_init(
    debounce_filter *filter,
    hal_u8 required_samples,
    hal_bool initial_level)
{
    hal_status status = HAL_ERR_ARG;
    if (filter != HAL_NULL)
    {
        filter->configured = HAL_FALSE;
        if (required_samples > 0U)
        {
            hal_bool level = (initial_level != HAL_FALSE) ? HAL_TRUE : HAL_FALSE;
            filter->required_samples = required_samples;
            filter->consecutive_samples = 0U;
            filter->candidate_level = level;
            filter->stable_level = level;
            filter->configured = HAL_TRUE;
            status = HAL_OK;
        }
    }
    return status;
}

hal_status debounce_reset(debounce_filter *filter)
{
    hal_status status = HAL_ERR_ARG;
    if ((filter != HAL_NULL) && (filter->configured == HAL_TRUE))
    {
        filter->consecutive_samples = 0U;
        filter->candidate_level = filter->stable_level;
        status = HAL_OK;
    }
    return status;
}

hal_status debounce_step(
    debounce_filter *filter,
    hal_bool sample,
    hal_bool *stable_out)
{
    hal_status status = HAL_ERR_ARG;
    if ((filter != HAL_NULL) && (stable_out != HAL_NULL) &&
        (filter->configured == HAL_TRUE))
    {
        hal_bool level = (sample != HAL_FALSE) ? HAL_TRUE : HAL_FALSE;
        if (level != filter->candidate_level)
        {
            filter->candidate_level = level;
            filter->consecutive_samples = 1U;
        }
        else if (filter->consecutive_samples < filter->required_samples)
        {
            filter->consecutive_samples++;
        }
        else
        {
            /* Already reached required_samples: hold count. */
        }
        if (filter->consecutive_samples >= filter->required_samples)
        {
            filter->stable_level = filter->candidate_level;
        }
        *stable_out = filter->stable_level;
        status = HAL_OK;
    }
    return status;
}
