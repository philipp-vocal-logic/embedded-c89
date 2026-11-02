#include "support/dlt_ringbuffer.h"

static dlt_ringbuffer *active_ring = HAL_NULL;

static hal_bool is_ring_ready(const dlt_ringbuffer *ring)
{
    return ((ring != HAL_NULL) && (ring->capacity > 0U) &&
            (ring->capacity <= DLT_RINGBUFFER_MAX_SLOTS))
               ? HAL_TRUE
               : HAL_FALSE;
}

static void copy_slot(hal_u8 *destination, const hal_u8 *source, hal_u8 length)
{
    hal_u8 index;
    for (index = 0U; index < DLT_RINGBUFFER_SLOT_BYTES; index++)
    {
        destination[index] = (index < length) ? source[index] : 0U;
    }
}

static void read_slot(
    const dlt_ringbuffer *ring, hal_u8 slot, hal_u8 *packet_out, hal_u8 *length_out)
{
    hal_u8 index;
    hal_u8 length = ring->lengths[slot];
    for (index = 0U; index < length; index++)
    {
        packet_out[index] = ring->slots[slot][index];
    }
    *length_out = length;
}

static hal_status push_packet(dlt_ringbuffer *ring, const hal_u8 *octets, hal_u8 length)
{
    hal_status status = HAL_ERR_ARG;
    if ((is_ring_ready(ring) == HAL_TRUE) && (octets != HAL_NULL) && (length > 0U) &&
        (length <= DLT_RINGBUFFER_SLOT_BYTES))
    {
        copy_slot(ring->slots[ring->tail], octets, length);
        ring->lengths[ring->tail] = length;
        ring->tail = (hal_u8)((ring->tail + 1U) % ring->capacity);
        if (ring->count < ring->capacity)
        {
            ring->count++;
        }
        else
        {
            ring->head = (hal_u8)((ring->head + 1U) % ring->capacity);
            ring->overwrite_count++;
        }
        ring->write_count++;
        status = HAL_OK;
    }
    return status;
}

hal_status dlt_ringbuffer_init(dlt_ringbuffer *ring, hal_u8 capacity)
{
    hal_status status = HAL_ERR_ARG;
    active_ring = HAL_NULL;
    if (ring != HAL_NULL)
    {
        ring->capacity = 0U;
        if ((capacity > 0U) && (capacity <= DLT_RINGBUFFER_MAX_SLOTS))
        {
            ring->write_count = 0U;
            ring->overwrite_count = 0U;
            ring->capacity = capacity;
            ring->head = 0U;
            ring->tail = 0U;
            ring->count = 0U;
            active_ring = ring;
            status = HAL_OK;
        }
    }
    return status;
}

hal_status dlt_ringbuffer_push(dlt_ringbuffer *ring, const hal_u8 *octets, hal_u8 length)
{
    return push_packet(ring, octets, length);
}

hal_status dlt_ringbuffer_write(const hal_u8 *octets, hal_u8 length)
{
    return push_packet(active_ring, octets, length);
}

hal_status dlt_ringbuffer_pop(dlt_ringbuffer *ring, hal_u8 *packet_out, hal_u8 *length_out)
{
    hal_status status = HAL_ERR_ARG;
    if ((is_ring_ready(ring) == HAL_TRUE) && (packet_out != HAL_NULL) && (length_out != HAL_NULL))
    {
        if (ring->count == 0U)
        {
            status = HAL_ERR_EMPTY;
        }
        else
        {
            read_slot(ring, ring->head, packet_out, length_out);
            ring->head = (hal_u8)((ring->head + 1U) % ring->capacity);
            ring->count--;
            status = HAL_OK;
        }
    }
    return status;
}

hal_status dlt_ringbuffer_read(
    const dlt_ringbuffer *ring, hal_u8 index, hal_u8 *packet_out, hal_u8 *length_out)
{
    hal_status status = HAL_ERR_ARG;
    if ((is_ring_ready(ring) == HAL_TRUE) && (packet_out != HAL_NULL) && (length_out != HAL_NULL))
    {
        if (ring->count == 0U)
        {
            status = HAL_ERR_EMPTY;
        }
        else if (index >= ring->count)
        {
            status = HAL_ERR_RANGE;
        }
        else
        {
            hal_u8 slot = (hal_u8)((ring->head + index) % ring->capacity);
            read_slot(ring, slot, packet_out, length_out);
            status = HAL_OK;
        }
    }
    return status;
}

hal_u8 dlt_ringbuffer_count(const dlt_ringbuffer *ring)
{
    return (is_ring_ready(ring) == HAL_TRUE) ? ring->count : 0U;
}

hal_u32 dlt_ringbuffer_writes(const dlt_ringbuffer *ring)
{
    return (is_ring_ready(ring) == HAL_TRUE) ? ring->write_count : 0U;
}

hal_u32 dlt_ringbuffer_overwrites(const dlt_ringbuffer *ring)
{
    return (is_ring_ready(ring) == HAL_TRUE) ? ring->overwrite_count : 0U;
}
