/* Minimal RISC-V (ESP32-C6) startup: trap vector, stack pointer, shared C runtime init. */
#include "port_runtime.h"

void esp32c6_entry(void);
void esp32c6_reset(void);

__attribute__((aligned(256), used)) static void esp32c6_fault(void)
{
    for (;;)
    {
        /* Halt: a debugger can inspect the current state. */
    }
}

void esp32c6_reset(void)
{
    port_runtime_start();
    esp32c6_fault();
}

/* OpenOCD sets PC to esp32c6_entry on RISC-V SRAM loads; disable MIE, install trap vector and SP. */
__attribute__((section(".entry"), naked, used)) void esp32c6_entry(void)
{
    __asm__ volatile(
        "csrci mstatus, 8\n\t"
        "la t0, esp32c6_fault\n\t"
        "csrw mtvec, t0\n\t"
        "la sp, port_stack_top\n\t"
        "j esp32c6_reset");
}
