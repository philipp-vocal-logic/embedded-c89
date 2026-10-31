/* Fixed-point Q8 and saturating 32-bit integer arithmetic without overflow UB. */
#ifndef DSP_MATH_H
#define DSP_MATH_H

#include "hal/hal_types.h"

hal_i32 dsp_sat_add(hal_i32 left_op, hal_i32 right_op);
hal_i32 dsp_sat_sub(hal_i32 left_op, hal_i32 right_op);
hal_i32 dsp_sat_mul(hal_i32 left_op, hal_i32 right_op);
hal_i32 dsp_abs_sat(hal_i32 sample);
hal_i32 dsp_mul_q8_sat(hal_i32 sample, hal_i32 gain_q8);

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

hal_status dsp_lerp_q8(
    hal_i32 start_pt,
    hal_i32 end_pt,
    hal_i32 frac_q8,
    hal_i32 *interp_out);

#endif /* DSP_MATH_H */
