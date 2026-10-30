/* Logical board signal: a pin plus direction, pull and active level. */
#ifndef HAL_SIGNAL_H
#define HAL_SIGNAL_H

#include "hal/hal_gpio.h"

typedef struct
{
    hal_u8 pin;
    hal_dir dir;
    hal_pull pull;
    hal_bool active_high;
} hal_signal;

hal_status hal_signal_configure(const hal_signal *signal);
hal_status hal_signal_set(const hal_signal *signal, hal_bool active);
hal_status hal_signal_get(const hal_signal *signal, hal_bool *active);

#endif /* HAL_SIGNAL_H */
