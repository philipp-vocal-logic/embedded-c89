/* Bounded circular windowed moving average digital filter without overflow drift. */
#ifndef MOVING_AVG_H
#define MOVING_AVG_H

#include "hal/hal_types.h"

#define MOVING_AVG_MAX_WIN 8U

typedef struct
{
    hal_i32 history[MOVING_AVG_MAX_WIN];
    hal_u8 window;
    hal_u8 cursor;
    hal_u8 count;
} moving_avg;

hal_status moving_avg_init(moving_avg *filter, hal_u8 window);
hal_status moving_avg_reset(moving_avg *filter);
hal_status moving_avg_step(moving_avg *filter, hal_i32 sample, hal_i32 *filtered);

#endif /* MOVING_AVG_H */
