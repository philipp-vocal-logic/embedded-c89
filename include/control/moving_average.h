/* Bounded circular windowed moving average digital filter without overflow drift. */
#ifndef MOVING_AVERAGE_H
#define MOVING_AVERAGE_H

#include "hal/hal_types.h"
#include "support/ring_queue.h"

#define MOVING_AVERAGE_MAX_WINDOW 8U

typedef struct
{
    ring_queue queue;
    hal_u8 window;
} moving_average;

hal_status moving_average_init(moving_average *filter, hal_u8 window);
hal_status moving_average_reset(moving_average *filter);
hal_status moving_average_step(moving_average *filter, hal_i32 sample, hal_i32 *filtered);

#endif /* MOVING_AVERAGE_H */
