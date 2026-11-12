/* RP2040 1 MHz timer tick generator lives in the watchdog peripheral. */
#include "rp2xxx_tick.h"

#define RP2040_WATCHDOG_BASE 0x40058000U
#define RP2040_WATCHDOG_TICK (RP2040_WATCHDOG_BASE + 0x2CU)
#define RP2040_WATCHDOG_TICK_ENABLE 0x00000200U

void rp2xxx_enable_tick_clock(hal_u32 reference_mhz)
{
    RP2XXX_REGISTER(RP2040_WATCHDOG_TICK) = RP2040_WATCHDOG_TICK_ENABLE | reference_mhz;
}
