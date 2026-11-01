/* Fixed-point Q8 and saturating 32-bit integer arithmetic without overflow UB. */
#ifndef DSP_MATH_H
#define DSP_MATH_H

#include "hal/hal_types.h"

hal_i32 dsp_saturating_add(hal_i32 left_operand, hal_i32 right_operand);
hal_i32 dsp_saturating_subtract(hal_i32 left_operand, hal_i32 right_operand);
hal_i32 dsp_saturating_multiply(hal_i32 left_operand, hal_i32 right_operand);
hal_i32 dsp_saturating_absolute(hal_i32 sample);
hal_i32 dsp_saturating_multiply_q8(hal_i32 sample, hal_i32 gain_q8);

hal_status dsp_clamp(
    hal_i32 sample,
    hal_i32 low_limit,
    hal_i32 high_limit,
    hal_i32 *clamped);

hal_status dsp_deadband(hal_i32 sample, hal_i32 threshold, hal_i32 *output);

hal_status dsp_slew_limit(
    hal_i32 current,
    hal_i32 target,
    hal_i32 max_step,
    hal_i32 *next_out);

hal_status dsp_linear_interpolate_q8(
    hal_i32 start_point,
    hal_i32 end_point,
    hal_i32 fraction_q8,
    hal_i32 *interpolated_out);

#endif /* DSP_MATH_H */
