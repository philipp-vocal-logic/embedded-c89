#include "hal/hal_types.h"
#include "port_runtime.h"

/* Linker script section boundary symbols. */
extern hal_u32 port_copy_load[];
extern hal_u32 port_copy_start[];
extern hal_u32 port_copy_end[];
extern hal_u32 port_zero_start[];
extern hal_u32 port_zero_end[];

int main(void);

/* Word count between two linker symbols, computed on addresses (not pointers)
 * because they denote different objects. */
static hal_u32 word_count(const hal_u32 *start, const hal_u32 *end)
{
    return ((hal_u32)end - (hal_u32)start) / (hal_u32)sizeof(hal_u32);
}

void port_runtime_start(void)
{
    hal_u32 index;
    const hal_u32 copy_words = word_count(port_copy_start, port_copy_end);
    const hal_u32 zero_words = word_count(port_zero_start, port_zero_end);
    for (index = 0U; index < copy_words; index++)
    {
        port_copy_start[index] = port_copy_load[index];
    }
    for (index = 0U; index < zero_words; index++)
    {
        port_zero_start[index] = 0U;
    }
    (void)main();
}
