/* Bounded static FIFO ring queue and LIFO stack without dynamic allocation. */
#ifndef CONTAINERS_H
#define CONTAINERS_H

#include "hal/hal_types.h"

#define RING_QUEUE_MAX_CAP 16U
#define LIFO_STACK_MAX_CAP 16U

typedef struct
{
    hal_i32 slots[RING_QUEUE_MAX_CAP];
    hal_u8 capacity;
    hal_u8 head;
    hal_u8 tail;
    hal_u8 count;
} ring_queue;

typedef struct
{
    hal_i32 slots[LIFO_STACK_MAX_CAP];
    hal_u8 capacity;
    hal_u8 top;
} lifo_stack;

hal_status ring_queue_init(ring_queue *queue, hal_u8 capacity);
hal_status ring_queue_push(ring_queue *queue, hal_i32 sample);
hal_status ring_queue_pop(ring_queue *queue, hal_i32 *sample);
hal_status ring_queue_peek(const ring_queue *queue, hal_i32 *sample);
hal_status ring_queue_clear(ring_queue *queue);
hal_u8 ring_queue_count(const ring_queue *queue);
hal_bool ring_queue_is_empty(const ring_queue *queue);
hal_bool ring_queue_is_full(const ring_queue *queue);

hal_status lifo_stack_init(lifo_stack *stack, hal_u8 capacity);
hal_status lifo_stack_push(lifo_stack *stack, hal_i32 sample);
hal_status lifo_stack_pop(lifo_stack *stack, hal_i32 *sample);
hal_status lifo_stack_peek(const lifo_stack *stack, hal_i32 *sample);
hal_status lifo_stack_clear(lifo_stack *stack);
hal_u8 lifo_stack_count(const lifo_stack *stack);
hal_bool lifo_stack_is_empty(const lifo_stack *stack);
hal_bool lifo_stack_is_full(const lifo_stack *stack);

#endif /* CONTAINERS_H */
