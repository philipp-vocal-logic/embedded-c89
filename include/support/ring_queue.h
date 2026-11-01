/* Bounded static FIFO circular ring queue without dynamic allocation. */
#ifndef RING_QUEUE_H
#define RING_QUEUE_H

#include "hal/hal_types.h"

#define RING_QUEUE_MAX_CAPACITY 16U

typedef struct
{
    hal_i32 slots[RING_QUEUE_MAX_CAPACITY];
    hal_u8 capacity;
    hal_u8 head;
    hal_u8 tail;
    hal_u8 count;
} ring_queue;

hal_status ring_queue_init(ring_queue *queue, hal_u8 capacity);
hal_status ring_queue_push(ring_queue *queue, hal_i32 sample);
hal_status ring_queue_pop(ring_queue *queue, hal_i32 *sample);
hal_status ring_queue_peek(const ring_queue *queue, hal_i32 *sample);
hal_status ring_queue_clear(ring_queue *queue);
hal_u8 ring_queue_count(const ring_queue *queue);
hal_bool ring_queue_is_empty(const ring_queue *queue);
hal_bool ring_queue_is_full(const ring_queue *queue);

#endif /* RING_QUEUE_H */
