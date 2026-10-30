#include "support/dsp_math.h"

static hal_i32 sat_add_core(hal_i32 left_op, hal_i32 right_op)
{
    hal_i32 result;
    if ((right_op > 0) && (left_op > (HAL_I32_MAX - right_op)))
    {
        result = HAL_I32_MAX;
    }
    else if ((right_op < 0) && (left_op < (HAL_I32_MIN - right_op)))
    {
        result = HAL_I32_MIN;
    }
    else
    {
        result = left_op + right_op;
    }
    return result;
}

static hal_i32 sat_sub_core(hal_i32 left_op, hal_i32 right_op)
{
    hal_i32 result;
    if ((right_op < 0) && (left_op > (HAL_I32_MAX + right_op)))
    {
        result = HAL_I32_MAX;
    }
    else if ((right_op > 0) && (left_op < (HAL_I32_MIN + right_op)))
    {
        result = HAL_I32_MIN;
    }
    else
    {
        result = left_op - right_op;
    }
    return result;
}

hal_i32 dsp_sat_add(hal_i32 left_op, hal_i32 right_op)
{
    return sat_add_core(left_op, right_op);
}

hal_i32 dsp_sat_sub(hal_i32 left_op, hal_i32 right_op)
{
    return sat_sub_core(left_op, right_op);
}

hal_i32 dsp_abs_sat(hal_i32 sample)
{
    hal_i32 result;
    if (sample == HAL_I32_MIN)
    {
        result = HAL_I32_MAX;
    }
    else
    {
        result = (sample < 0) ? -sample : sample;
    }
    return result;
}

hal_status dsp_clamp(hal_i32 sample, hal_i32 low_limit, hal_i32 high_limit, hal_i32 *clamped)
{
    hal_status status = HAL_ERR_ARG;
    if ((clamped != HAL_NULL) && (low_limit <= high_limit))
    {
        hal_i32 bounded = (sample < low_limit) ? low_limit : sample;
        *clamped = (bounded > high_limit) ? high_limit : bounded;
        status = HAL_OK;
    }
    return status;
}

hal_status dsp_deadband(hal_i32 sample, hal_i32 threshold, hal_i32 *output)
{
    hal_status status = HAL_ERR_ARG;
    if ((output != HAL_NULL) && (threshold >= 0))
    {
        if (sample > threshold)
        {
            *output = sample - threshold;
        }
        else if (sample < -threshold)
        {
            *output = sample + threshold;
        }
        else
        {
            *output = 0;
        }
        status = HAL_OK;
    }
    return status;
}

hal_status dsp_slew_limit(hal_i32 current, hal_i32 target, hal_i32 max_step, hal_i32 *next_out)
{
    hal_status status = HAL_ERR_ARG;
    if ((next_out != HAL_NULL) && (max_step >= 0))
    {
        hal_i32 up_limit = sat_add_core(current, max_step);
        hal_i32 down_limit = sat_sub_core(current, max_step);
        hal_i32 upper_clamped = (target > up_limit) ? up_limit : target;
        *next_out = (upper_clamped < down_limit) ? down_limit : upper_clamped;
        status = HAL_OK;
    }
    return status;
}

hal_status dsp_lerp_q8(hal_i32 start_pt, hal_i32 end_pt, hal_i32 frac_q8, hal_i32 *interp_out)
{
    hal_status status = HAL_ERR_ARG;
    if (interp_out != HAL_NULL)
    {
        if ((frac_q8 < 0) || (frac_q8 > 256))
        {
            status = HAL_ERR_RANGE;
        }
        else
        {
            hal_i32 span = sat_sub_core(end_pt, start_pt);
            hal_i32 scaled = ((span / 256) * frac_q8) + (((span % 256) * frac_q8) / 256);
            *interp_out = sat_add_core(start_pt, scaled);
            status = HAL_OK;
        }
    }
    return status;
}
