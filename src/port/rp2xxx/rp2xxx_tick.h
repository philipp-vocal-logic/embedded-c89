/* RP2xxx MMIO access macro and chip-specific 1 MHz tick clock hook. */
#ifndef RP2XXX_TICK_H
#define RP2XXX_TICK_H

#include "hal/hal_types.h"

#define RP2XXX_REGISTER(address) (*(volatile hal_u32 *)(address))

void rp2xxx_enable_tick_clock(hal_u32 reference_mhz);

#endif /* RP2XXX_TICK_H */
