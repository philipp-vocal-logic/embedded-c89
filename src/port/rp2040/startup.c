/* Minimal Cortex-M0+ startup: vector table, .data copy, .bss clear, main(). */
#include "hal/hal_types.h"

typedef void (*rp2040_handler)(void);

typedef struct
{
    void *stack_top;
    rp2040_handler handlers[15];
} rp2040_vectors;

/* Linker script symbols (rp2040.ld). */
extern hal_u32 rp2040_stack_top;
extern hal_u32 rp2040_copy_load[];
extern hal_u32 rp2040_copy_start[];
extern hal_u32 rp2040_copy_end[];
extern hal_u32 rp2040_zero_start[];
extern hal_u32 rp2040_zero_end[];

extern const rp2040_vectors rp2040_vector_table;
int main(void);
void rp2040_reset(void);

static void rp2040_fault(void)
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

void rp2040_reset(void)
{
    hal_u32 index;
    const hal_u32 copy_words = word_count(rp2040_copy_start, rp2040_copy_end);
    const hal_u32 zero_words = word_count(rp2040_zero_start, rp2040_zero_end);
    for (index = 0U; index < copy_words; index++)
    {
        rp2040_copy_start[index] = rp2040_copy_load[index];
    }
    for (index = 0U; index < zero_words; index++)
    {
        rp2040_zero_start[index] = 0U;
    }
    (void)main();
    rp2040_fault();
}

__attribute__((section(".vectors"), used)) const rp2040_vectors rp2040_vector_table = {
    &rp2040_stack_top,
    {rp2040_reset, rp2040_fault, rp2040_fault, rp2040_fault, rp2040_fault, rp2040_fault,
     rp2040_fault, rp2040_fault, rp2040_fault, rp2040_fault, rp2040_fault, rp2040_fault,
     rp2040_fault, rp2040_fault, rp2040_fault}};
