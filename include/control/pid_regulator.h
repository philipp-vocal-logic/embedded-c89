/* Discrete PID regulator with Q8 gains, millisecond time step and anti-windup. */
#ifndef PID_REGULATOR_H
#define PID_REGULATOR_H

#include "control/integrator.h"
#include "hal/hal_types.h"

typedef struct
{
    hal_i32 kp_q8;
    hal_i32 ki_q8;
    hal_i32 kd_q8;
    hal_u32 dt_ms;
    hal_i32 low_limit;
    hal_i32 high_limit;
} pid_config;

typedef struct
{
    pid_config config;
    integrator_state integrator;
    hal_i32 previous_measurement;
    hal_bool has_previous;
    hal_bool configured;
} pid_controller;

hal_status pid_init(pid_controller *pid, const pid_config *config);
hal_status pid_reset(pid_controller *pid);
hal_status pid_step(
    pid_controller *pid,
    hal_i32 setpoint,
    hal_i32 measurement,
    hal_i32 *control_out);

#endif /* PID_REGULATOR_H */
