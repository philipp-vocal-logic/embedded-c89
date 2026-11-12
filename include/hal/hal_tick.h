/* Millisecond tick; wraps modulo 2^32, consumers must use unsigned deltas. */
#ifndef HAL_TICK_H
#define HAL_TICK_H

#include "hal/hal_types.h"

void hal_tick_init(void);
hal_u32 hal_tick_now_ms(void);

/* Raw 1 MHz microsecond counter hooks implemented by the linked port. */
void hal_port_tick_init(void);
hal_u32 hal_port_tick_us(void);

#endif /* HAL_TICK_H */
