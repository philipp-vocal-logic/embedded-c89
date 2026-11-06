/* Minimal Cortex-M33 startup: vector table, .data copy, .bss clear, main(). */
#include "hal/hal_types.h"

typedef void (*rp2350_handler)(void);

typedef struct
{
    void *stack_top;
    rp2350_handler handlers[15];
} rp2350_vectors;

/* Linker script symbols (rp2350.ld). */
extern hal_u32 rp2350_stack_top;
extern hal_u32 rp2350_copy_load[];
extern hal_u32 rp2350_copy_start[];
extern hal_u32 rp2350_copy_end[];
extern hal_u32 rp2350_zero_start[];
extern hal_u32 rp2350_zero_end[];

extern const rp2350_vectors rp2350_vector_table;
int main(void);
void rp2350_reset(void);

static void rp2350_fault(void)
{
    for (;;)
    {
        /* Halt: a debugger can inspect the stacked frame. */
    }
}

/* Word count between two linker symbols, computed on addresses (not pointers)
 * because they denote different objects. */
static hal_u32 word_count(const hal_u32 *start, const hal_u32 *end)
{
    return ((hal_u32)end - (hal_u32)start) / (hal_u32)sizeof(hal_u32);
}

void rp2350_reset(void)
{
    hal_u32 index;
    const hal_u32 copy_words = word_count(rp2350_copy_start, rp2350_copy_end);
    const hal_u32 zero_words = word_count(rp2350_zero_start, rp2350_zero_end);
    for (index = 0U; index < copy_words; index++)
    {
        rp2350_copy_start[index] = rp2350_copy_load[index];
    }
    for (index = 0U; index < zero_words; index++)
    {
        rp2350_zero_start[index] = 0U;
    }
    (void)main();
    rp2350_fault();
}

__attribute__((section(".vectors"), used)) const rp2350_vectors rp2350_vector_table = {
    &rp2350_stack_top,
    {rp2350_reset, rp2350_fault, rp2350_fault, rp2350_fault, rp2350_fault, rp2350_fault,
     rp2350_fault, rp2350_fault, rp2350_fault, rp2350_fault, rp2350_fault, rp2350_fault,
     rp2350_fault, rp2350_fault, rp2350_fault}};
