#include "support/ring_queue.h"

static hal_bool is_queue_ready(const ring_queue *queue)
{
    return ((queue != HAL_NULL) && (queue->capacity > 0U) &&
            (queue->capacity <= RING_QUEUE_MAX_CAPACITY))
               ? HAL_TRUE
               : HAL_FALSE;
}

hal_status ring_queue_init(ring_queue *queue, hal_u8 capacity)
{
    hal_status status = HAL_ERR_ARG;
    if (queue != HAL_NULL)
    {
        queue->capacity = 0U;
        if ((capacity > 0U) && (capacity <= RING_QUEUE_MAX_CAPACITY))
        {
            queue->capacity = capacity;
            queue->head = 0U;
            queue->tail = 0U;
            queue->count = 0U;
            status = HAL_OK;
        }
    }
    return status;
}

hal_status ring_queue_push(ring_queue *queue, hal_i32 sample)
{
    hal_status status = HAL_ERR_ARG;
    if (is_queue_ready(queue) == HAL_TRUE)
    {
        if (queue->count >= queue->capacity)
        {
            status = HAL_ERR_FULL;
        }
        else
        {
            queue->slots[queue->tail] = sample;
            queue->tail = (hal_u8)((queue->tail + 1U) % queue->capacity);
            queue->count++;
            status = HAL_OK;
        }
    }
    return status;
}

hal_status ring_queue_pop(ring_queue *queue, hal_i32 *sample)
{
    hal_status status = HAL_ERR_ARG;
    if ((is_queue_ready(queue) == HAL_TRUE) && (sample != HAL_NULL))
    {
        if (queue->count == 0U)
        {
            status = HAL_ERR_EMPTY;
        }
        else
        {
            *sample = queue->slots[queue->head];
            queue->head = (hal_u8)((queue->head + 1U) % queue->capacity);
            queue->count--;
            status = HAL_OK;
        }
    }
    return status;
}

hal_status ring_queue_peek(const ring_queue *queue, hal_i32 *sample)
{
    hal_status status = HAL_ERR_ARG;
    if ((is_queue_ready(queue) == HAL_TRUE) && (sample != HAL_NULL))
    {
        if (queue->count == 0U)
        {
            status = HAL_ERR_EMPTY;
        }
        else
        {
            *sample = queue->slots[queue->head];
            status = HAL_OK;
        }
    }
    return status;
}

hal_status ring_queue_clear(ring_queue *queue)
{
    hal_status status = HAL_ERR_ARG;
    if (is_queue_ready(queue) == HAL_TRUE)
    {
        queue->head = 0U;
        queue->tail = 0U;
        queue->count = 0U;
        status = HAL_OK;
    }
    return status;
}

hal_u8 ring_queue_count(const ring_queue *queue)
{
    return (is_queue_ready(queue) == HAL_TRUE) ? queue->count : 0U;
}

hal_bool ring_queue_is_empty(const ring_queue *queue)
{
    return ((is_queue_ready(queue) == HAL_FALSE) || (queue->count == 0U)) ? HAL_TRUE : HAL_FALSE;
}

hal_bool ring_queue_is_full(const ring_queue *queue)
{
    return ((is_queue_ready(queue) == HAL_TRUE) && (queue->count >= queue->capacity))
               ? HAL_TRUE
               : HAL_FALSE;
}
