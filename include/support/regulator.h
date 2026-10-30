/* Discrete PID controller (Q8 gains, anti-windup, derivative on measurement) and hysteresis. */
#ifndef REGULATOR_H
#define REGULATOR_H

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

typedef struct
{
    hal_i32 low_edge;
    hal_i32 high_edge;
    hal_bool active;
    hal_bool configured;
} hysteresis_reg;

hal_status pid_init(pid_controller *pid, const pid_config *config);
hal_status pid_reset(pid_controller *pid);
hal_status pid_step(
    pid_controller *pid,
    hal_i32 setpoint,
    hal_i32 measurement,
    hal_i32 *control_out);

hal_status hysteresis_init(
    hysteresis_reg *reg,
    hal_i32 low_edge,
    hal_i32 high_edge,
    hal_bool initial_active);

hal_status hysteresis_step(
    hysteresis_reg *reg,
    hal_i32 measurement,
    hal_bool *active_out);

#endif /* REGULATOR_H */
