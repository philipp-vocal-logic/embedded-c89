/* Bounded circular windowed moving average digital filter without overflow drift. */
#ifndef MOVING_AVERAGE_H
#define MOVING_AVERAGE_H

#include "hal/hal_types.h"

#define MOVING_AVERAGE_MAX_WINDOW 8U

typedef struct
{
    hal_i32 history[MOVING_AVERAGE_MAX_WINDOW];
    hal_u8 window;
    hal_u8 cursor;
    hal_u8 count;
} moving_average;

hal_status moving_average_init(moving_average *filter, hal_u8 window);
hal_status moving_average_reset(moving_average *filter);
hal_status moving_average_step(moving_average *filter, hal_i32 sample, hal_i32 *filtered);

#endif /* MOVING_AVERAGE_H */
