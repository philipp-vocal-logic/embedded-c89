/* Discrete PID regulator with Q8 gains, integral anti-windup and derivative on measurement. */
#ifndef PID_REGULATOR_H
#define PID_REGULATOR_H

#include "hal/hal_types.h"

typedef struct
{
    hal_i32 kp_q8;
    hal_i32 ki_q8;
    hal_i32 kd_q8;
    hal_i32 low_limit;
    hal_i32 high_limit;
} pid_config;

typedef struct
{
    pid_config config;
    hal_i32 integral;
    hal_i32 prev_measurement;
    hal_bool has_prev;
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
