/* Two-point bang-bang hysteresis switching regulator with dead-zone retention. */
#ifndef HYSTERESIS_REG_H
#define HYSTERESIS_REG_H

#include "hal/hal_types.h"

typedef struct
{
    hal_i32 low_edge;
    hal_i32 high_edge;
    hal_bool active;
    hal_bool configured;
} hysteresis_reg;

hal_status hysteresis_init(
    hysteresis_reg *reg,
    hal_i32 low_edge,
    hal_i32 high_edge,
    hal_bool initial_active);

hal_status hysteresis_step(
    hysteresis_reg *reg,
    hal_i32 measurement,
    hal_bool *active_out);

#endif /* HYSTERESIS_REG_H */
