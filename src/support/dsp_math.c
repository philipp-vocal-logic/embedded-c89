#include "support/dsp_math.h"

static hal_u32 magnitude_u32(hal_i32 sample)
{
    hal_u32 raw = (hal_u32)sample;
    return (sample < 0) ? (0U - raw) : raw;
}
static hal_i32 signed_from_magnitude(hal_u32 magnitude, int is_negative)
{
    hal_u32 clamped_magnitude = (magnitude > 0x7FFFFFFFU) ? 0x7FFFFFFFU : magnitude;
    hal_i32 positive_result = (hal_i32)clamped_magnitude;
    hal_i32 negative_result = (magnitude >= 0x80000000U) ? HAL_I32_MIN : -positive_result;
    return (is_negative != 0) ? negative_result : positive_result;
}
static hal_i32 interpolate_core(hal_i32 start_point, hal_i32 end_point, hal_u32 fraction_u)
{
    hal_u32 start_u = (hal_u32)start_point;
    hal_u32 end_u = (hal_u32)end_point;
    hal_u32 span = (end_point >= start_point) ? (end_u - start_u) : (start_u - end_u);
    hal_u32 step = ((span >> 8U) * fraction_u) + (((span & 0xFFU) * fraction_u) >> 8U);
    hal_u32 raw = (end_point >= start_point) ? (start_u + step) : (start_u - step);
    return (hal_i32)raw;
}
hal_i32 dsp_saturating_add(hal_i32 left_operand, hal_i32 right_operand)
{
    hal_i32 result;
    if ((right_operand > 0) && (left_operand > (HAL_I32_MAX - right_operand)))
    {
        result = HAL_I32_MAX;
    }
    else if ((right_operand < 0) && (left_operand < (HAL_I32_MIN - right_operand)))
    {
        result = HAL_I32_MIN;
    }
    else
    {
        result = left_operand + right_operand;
    }
    return result;
}
hal_i32 dsp_saturating_subtract(hal_i32 left_operand, hal_i32 right_operand)
{
    hal_i32 result;
    if ((right_operand < 0) && (left_operand > (HAL_I32_MAX + right_operand)))
    {
        result = HAL_I32_MAX;
    }
    else if ((right_operand > 0) && (left_operand < (HAL_I32_MIN + right_operand)))
    {
        result = HAL_I32_MIN;
    }
    else
    {
        result = left_operand - right_operand;
    }
    return result;
}
hal_i32 dsp_saturating_multiply(hal_i32 left_operand, hal_i32 right_operand)
{
    hal_u32 left_magnitude = magnitude_u32(left_operand);
    hal_u32 right_magnitude = magnitude_u32(right_operand);
    hal_u32 product = 0U;
    if ((left_magnitude > 0U) && (right_magnitude > 0U))
    {
        product = (left_magnitude > (0x80000000U / right_magnitude))
                      ? 0x80000000U
                      : (left_magnitude * right_magnitude);
    }
    return signed_from_magnitude(product, (left_operand < 0) != (right_operand < 0));
}
hal_i32 dsp_saturating_absolute(hal_i32 sample)
{
    return (sample == HAL_I32_MIN) ? HAL_I32_MAX : ((sample < 0) ? -sample : sample);
}
hal_i32 dsp_saturating_multiply_q8(hal_i32 sample, hal_i32 gain_q8)
{
    hal_u32 sample_magnitude = magnitude_u32(sample);
    hal_u32 gain_magnitude = magnitude_u32(gain_q8);
    hal_u32 sample_high = sample_magnitude >> 8U;
    hal_u32 sample_low = sample_magnitude & 0xFFU;
    hal_u32 gain_high = gain_magnitude >> 8U;
    hal_u32 gain_low = gain_magnitude & 0xFFU;
    hal_u32 middle =
        (sample_high * gain_low) + (gain_high * sample_low) + ((sample_low * gain_low) >> 8U);
    hal_u32 total = (middle > 0x80000000U) ? 0x80000000U : middle;
    if ((sample_high > 0U) && (gain_high > (0x00800000U / sample_high)))
    {
        total = 0x80000000U;
    }
    else
    {
        hal_u32 high_part = (sample_high * gain_high) << 8U;
        total = (high_part > (0x80000000U - total)) ? 0x80000000U : (high_part + total);
    }
    return signed_from_magnitude(total, (sample < 0) != (gain_q8 < 0));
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
        hal_i32 high_cut = (sample > threshold) ? dsp_saturating_subtract(sample, threshold) : 0;
        *output = (sample < -threshold) ? dsp_saturating_add(sample, threshold) : high_cut;
        status = HAL_OK;
    }
    return status;
}
hal_status dsp_slew_limit(hal_i32 current, hal_i32 target, hal_i32 max_step, hal_i32 *next_out)
{
    hal_status status = HAL_ERR_ARG;
    if ((next_out != HAL_NULL) && (max_step >= 0))
    {
        hal_i32 up_limit = dsp_saturating_add(current, max_step);
        hal_i32 down_limit = dsp_saturating_subtract(current, max_step);
        hal_i32 upper_clamped = (target > up_limit) ? up_limit : target;
        *next_out = (upper_clamped < down_limit) ? down_limit : upper_clamped;
        status = HAL_OK;
    }
    return status;
}
hal_status dsp_linear_interpolate_q8(
    hal_i32 start_point,
    hal_i32 end_point,
    hal_i32 fraction_q8,
    hal_i32 *interpolated_out)
{
    hal_status status = HAL_ERR_ARG;
    if (interpolated_out != HAL_NULL)
    {
        status = ((fraction_q8 < 0) || (fraction_q8 > HAL_Q8_ONE)) ? HAL_ERR_RANGE : HAL_OK;
        if (status == HAL_OK)
        {
            *interpolated_out = interpolate_core(start_point, end_point, (hal_u32)fraction_q8);
        }
    }
    return status;
}
