/* First-order Q8 exponential moving average (EMA) low-pass digital filter. */
#ifndef EMA_FILTER_H
#define EMA_FILTER_H

#include "hal/hal_types.h"

typedef struct
{
    hal_u32 alpha_q8;
    hal_i32 state;
    hal_bool seeded;
} ema_filter;

hal_status ema_filter_init(ema_filter *filter, hal_u32 alpha_q8);
hal_status ema_filter_reset(ema_filter *filter);
hal_status ema_filter_step(ema_filter *filter, hal_i32 sample, hal_i32 *filtered);

#endif /* EMA_FILTER_H */
