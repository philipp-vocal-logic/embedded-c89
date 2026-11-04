/* Median-of-three digital filter stage for single-sample impulse spike rejection. */
#ifndef MEDIAN3_FILTER_H
#define MEDIAN3_FILTER_H

#include "hal/hal_types.h"

typedef struct
{
    hal_i32 previous_two[2];
    hal_u8 count;
    hal_bool configured;
} median3_filter;

hal_status median3_init(median3_filter *filter);
hal_status median3_reset(median3_filter *filter);
hal_status median3_step(median3_filter *filter, hal_i32 sample, hal_i32 *filtered);

#endif /* MEDIAN3_FILTER_H */
