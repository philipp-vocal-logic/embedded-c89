/* Digital filters: Q8 EMA low-pass, running moving average and median-of-3 spike filter. */
#ifndef SIGNAL_FILTER_H
#define SIGNAL_FILTER_H

#include "hal/hal_types.h"

#define MOVING_AVG_MAX_WIN 8U

typedef struct
{
    hal_u32 alpha_q8;
    hal_i32 state;
    hal_bool seeded;
} ema_filter;

typedef struct
{
    hal_i32 history[MOVING_AVG_MAX_WIN];
    hal_i32 sum;
    hal_u8 window;
    hal_u8 cursor;
    hal_u8 count;
} moving_avg;

typedef struct
{
    hal_i32 prev_two[2];
    hal_u8 count;
} median3_filter;

hal_status ema_filter_init(ema_filter *filter, hal_u32 alpha_q8);
hal_status ema_filter_reset(ema_filter *filter);
hal_status ema_filter_step(ema_filter *filter, hal_i32 sample, hal_i32 *filtered);

hal_status moving_avg_init(moving_avg *filter, hal_u8 window);
hal_status moving_avg_reset(moving_avg *filter);
hal_status moving_avg_step(moving_avg *filter, hal_i32 sample, hal_i32 *filtered);

hal_status median3_init(median3_filter *filter);
hal_status median3_step(median3_filter *filter, hal_i32 sample, hal_i32 *filtered);

#endif /* SIGNAL_FILTER_H */
