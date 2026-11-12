/* RP2350 1 MHz timer0 tick generator lives in the dedicated TICKS peripheral. */
#include "rp2xxx_tick.h"

#define RP2350_TICKS_BASE 0x40108000U
#define RP2350_TICKS_TIMER0_CONTROL (RP2350_TICKS_BASE + 0x18U)
#define RP2350_TICKS_TIMER0_CYCLES (RP2350_TICKS_BASE + 0x1CU)
#define RP2350_TICKS_TIMER0_ENABLE 0x00000001U

void rp2xxx_enable_tick_clock(hal_u32 reference_mhz)
{
    RP2XXX_REGISTER(RP2350_TICKS_TIMER0_CYCLES) = reference_mhz;
    RP2XXX_REGISTER(RP2350_TICKS_TIMER0_CONTROL) = RP2350_TICKS_TIMER0_ENABLE;
}
