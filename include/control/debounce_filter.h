/* Consecutive-sample digital debounce filter stage. */
#ifndef DEBOUNCE_FILTER_H
#define DEBOUNCE_FILTER_H

#include "hal/hal_types.h"

typedef struct
{
    hal_u8 required_samples;
    hal_u8 consecutive_samples;
    hal_bool candidate_level;
    hal_bool stable_level;
    hal_bool configured;
} debounce_filter;

hal_status debounce_init(
    debounce_filter *filter,
    hal_u8 required_samples,
    hal_bool initial_level);
hal_status debounce_reset(debounce_filter *filter);
hal_status debounce_step(
    debounce_filter *filter,
    hal_bool sample,
    hal_bool *stable_out);

#endif /* DEBOUNCE_FILTER_H */
