/* Clamped discrete-time integrator over millisecond step with anti-windup saturation bounds. */
#ifndef INTEGRATOR_H
#define INTEGRATOR_H

#include "hal/hal_types.h"

typedef struct
{
    hal_i32 ki_q8;
    hal_u32 dt_ms;
    hal_i32 low_limit;
    hal_i32 high_limit;
    hal_i32 accumulator;
    hal_bool configured;
} integrator_state;

hal_status integrator_init(
    integrator_state *integrator,
    hal_i32 ki_q8,
    hal_u32 dt_ms,
    hal_i32 low_limit,
    hal_i32 high_limit);

hal_status integrator_reset(integrator_state *integrator, hal_i32 initial);

hal_status integrator_step(
    integrator_state *integrator,
    hal_i32 rate_input,
    hal_i32 *accumulator_out);

#endif /* INTEGRATOR_H */
