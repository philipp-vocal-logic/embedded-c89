/* Bounded static LIFO stack without dynamic allocation. */
#ifndef LIFO_STACK_H
#define LIFO_STACK_H

#include "hal/hal_types.h"

#define LIFO_STACK_MAX_CAPACITY 16U

typedef struct
{
    hal_i32 slots[LIFO_STACK_MAX_CAPACITY];
    hal_u8 capacity;
    hal_u8 top;
} lifo_stack;

hal_status lifo_stack_init(lifo_stack *stack, hal_u8 capacity);
hal_status lifo_stack_push(lifo_stack *stack, hal_i32 sample);
hal_status lifo_stack_pop(lifo_stack *stack, hal_i32 *sample);
hal_status lifo_stack_peek(const lifo_stack *stack, hal_i32 *sample);
hal_status lifo_stack_clear(lifo_stack *stack);
hal_u8 lifo_stack_count(const lifo_stack *stack);
hal_bool lifo_stack_is_empty(const lifo_stack *stack);
hal_bool lifo_stack_is_full(const lifo_stack *stack);

#endif /* LIFO_STACK_H */
