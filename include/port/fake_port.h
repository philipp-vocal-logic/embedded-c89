/* Host fake HAL: inspectable pin state, fault injection and a settable tick. */
#ifndef FAKE_PORT_H
#define FAKE_PORT_H

#include "hal/hal_gpio.h"

void fake_port_reset(void);
void fake_port_set_input(hal_u8 pin, hal_bool high);
void fake_port_set_fault(hal_u8 pin, hal_bool faulty);
hal_bool fake_port_output(hal_u8 pin);
hal_bool fake_port_is_configured(hal_u8 pin);
hal_pull fake_port_pull(hal_u8 pin);
void fake_port_set_tick(hal_u32 now_ms);
void fake_port_set_tick_us(hal_u32 now_us);

#endif /* FAKE_PORT_H */
