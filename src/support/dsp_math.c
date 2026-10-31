#include "support/dsp_math.h"

static hal_u32 mag_u32(hal_i32 sample)
{
    hal_u32 raw = (hal_u32)sample;
    return (sample < 0) ? (0U - raw) : raw;
}
static hal_i32 signed_from_mag(hal_u32 mag, int neg)
{
    hal_u32 clamped_mag = (mag > 0x7FFFFFFFU) ? 0x7FFFFFFFU : mag;
    hal_i32 plus_res = (hal_i32)clamped_mag;
    hal_i32 neg_res = (mag >= 0x80000000U) ? HAL_I32_MIN : -plus_res;
    return (neg != 0) ? neg_res : plus_res;
}
static hal_i32 lerp_core(hal_i32 start_pt, hal_i32 end_pt, hal_u32 frac_u)
{
    hal_u32 start_u = (hal_u32)start_pt;
    hal_u32 end_u = (hal_u32)end_pt;
    hal_u32 span = (end_pt >= start_pt) ? (end_u - start_u) : (start_u - end_u);
    hal_u32 step = ((span >> 8U) * frac_u) + (((span & 0xFFU) * frac_u) >> 8U);
    hal_u32 raw = (end_pt >= start_pt) ? (start_u + step) : (start_u - step);
    return (hal_i32)raw;
}
hal_i32 dsp_sat_add(hal_i32 left_op, hal_i32 right_op)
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
hal_i32 dsp_sat_sub(hal_i32 left_op, hal_i32 right_op)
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
hal_i32 dsp_sat_mul(hal_i32 left_op, hal_i32 right_op)
{
    hal_u32 left_mag = mag_u32(left_op);
    hal_u32 right_mag = mag_u32(right_op);
    hal_u32 prod = 0U;
    if ((left_mag > 0U) && (right_mag > 0U))
    {
        prod = (left_mag > (0x80000000U / right_mag)) ? 0x80000000U : (left_mag * right_mag);
    }
    return signed_from_mag(prod, (left_op < 0) != (right_op < 0));
}

hal_i32 dsp_abs_sat(hal_i32 sample)
{
    return (sample == HAL_I32_MIN) ? HAL_I32_MAX : ((sample < 0) ? -sample : sample);
}

hal_i32 dsp_mul_q8_sat(hal_i32 sample, hal_i32 gain_q8)
{
    hal_u32 sample_mag = mag_u32(sample);
    hal_u32 gain_mag = mag_u32(gain_q8);
    hal_u32 s_hi = sample_mag >> 8U;
    hal_u32 s_lo = sample_mag & 0xFFU;
    hal_u32 g_hi = gain_mag >> 8U;
    hal_u32 g_lo = gain_mag & 0xFFU;
    hal_u32 mid = (s_hi * g_lo) + (g_hi * s_lo) + ((s_lo * g_lo) >> 8U);
    hal_u32 total = (mid > 0x80000000U) ? 0x80000000U : mid;
    if ((s_hi > 0U) && (g_hi > (0x00800000U / s_hi)))
    {
        total = 0x80000000U;
    }
    else
    {
        hal_u32 high_part = (s_hi * g_hi) << 8U;
        total = (high_part > (0x80000000U - total)) ? 0x80000000U : (high_part + total);
    }
    return signed_from_mag(total, (sample < 0) != (gain_q8 < 0));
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
        hal_i32 high_cut = (sample > threshold) ? dsp_sat_sub(sample, threshold) : 0;
        *output = (sample < -threshold) ? dsp_sat_add(sample, threshold) : high_cut;
        status = HAL_OK;
    }
    return status;
}

hal_status dsp_slew_limit(hal_i32 current, hal_i32 target, hal_i32 max_step, hal_i32 *next_out)
{
    hal_status status = HAL_ERR_ARG;
    if ((next_out != HAL_NULL) && (max_step >= 0))
    {
        hal_i32 up_limit = dsp_sat_add(current, max_step);
        hal_i32 down_limit = dsp_sat_sub(current, max_step);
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
        status = ((frac_q8 < 0) || (frac_q8 > 256)) ? HAL_ERR_RANGE : HAL_OK;
        if (status == HAL_OK)
        {
            *interp_out = lerp_core(start_pt, end_pt, (hal_u32)frac_q8);
        }
    }
    return status;
}
