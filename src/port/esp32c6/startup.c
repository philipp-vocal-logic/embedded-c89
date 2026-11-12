/* Minimal RISC-V (ESP32-C6) startup: stack pointer setup, .data copy, .bss clear, main(). */
#include "hal/hal_types.h"

/* Linker script symbols (esp32c6_sram.ld). */
extern hal_u32 esp32c6_copy_load[];
extern hal_u32 esp32c6_copy_start[];
extern hal_u32 esp32c6_copy_end[];
extern hal_u32 esp32c6_zero_start[];
extern hal_u32 esp32c6_zero_end[];

int main(void);
void esp32c6_entry(void);
void esp32c6_reset(void);

__attribute__((aligned(256), used)) static void esp32c6_fault(void)
{
    for (;;)
    {
        /* Halt: a debugger can inspect the current state. */
    }
}

/* Word count between two linker symbols, computed on addresses (not pointers)
 * because they denote different objects. */
static hal_u32 word_count(const hal_u32 *start, const hal_u32 *end)
{
    return ((hal_u32)end - (hal_u32)start) / (hal_u32)sizeof(hal_u32);
}

void esp32c6_reset(void)
{
    hal_u32 index;
    const hal_u32 copy_words = word_count(esp32c6_copy_start, esp32c6_copy_end);
    const hal_u32 zero_words = word_count(esp32c6_zero_start, esp32c6_zero_end);
    for (index = 0U; index < copy_words; index++)
    {
        esp32c6_copy_start[index] = esp32c6_copy_load[index];
    }
    for (index = 0U; index < zero_words; index++)
    {
        esp32c6_zero_start[index] = 0U;
    }
    (void)main();
    esp32c6_fault();
}

/* OpenOCD sets PC to esp32c6_entry on RISC-V SRAM loads; disable MIE, install trap vector and SP. */
__attribute__((section(".entry"), naked, used)) void esp32c6_entry(void)
{
    __asm__ volatile(
        "csrci mstatus, 8\n\t"
        "la t0, esp32c6_fault\n\t"
        "csrw mtvec, t0\n\t"
        "la sp, esp32c6_stack_top\n\t"
        "j esp32c6_reset");
}
