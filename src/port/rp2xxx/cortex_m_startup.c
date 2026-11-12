/* Minimal Cortex-M startup: architectural vector table, shared C runtime init, fault halt. */
#include "hal/hal_types.h"
#include "port_runtime.h"

typedef void (*port_handler)(void);

typedef struct
{
    void *stack_top;
    port_handler reset;
    port_handler nmi;
    port_handler hard_fault;
    port_handler memory_fault;
    port_handler bus_fault;
    port_handler usage_fault;
    port_handler secure_fault;
    port_handler reserved_8;
    port_handler reserved_9;
    port_handler reserved_10;
    port_handler supervisor_call;
    port_handler debug_monitor;
    port_handler reserved_13;
    port_handler pendsv;
    port_handler systick;
} port_vectors;

extern hal_u32 port_stack_top;
extern const port_vectors port_vector_table;
void port_reset(void);

static void port_fault(void)
{
    for (;;)
    {
        /* Halt: a debugger can inspect the stacked frame. */
    }
}

void port_reset(void)
{
    port_runtime_start();
    port_fault();
}

__attribute__((section(".vectors"), used)) const port_vectors port_vector_table = {
    &port_stack_top,
    port_reset,
    port_fault,
    port_fault,
    port_fault,
    port_fault,
    port_fault,
    port_fault,
    port_fault,
    port_fault,
    port_fault,
    port_fault,
    port_fault,
    port_fault,
    port_fault,
    port_fault};
