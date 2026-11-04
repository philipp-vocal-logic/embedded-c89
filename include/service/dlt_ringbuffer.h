/* Overwrite-oldest SRAM packet ringbuffer for periodic DLT server retrieval. */
#ifndef DLT_RINGBUFFER_H
#define DLT_RINGBUFFER_H

#include "hal/hal_types.h"

#define DLT_RINGBUFFER_MAX_SLOTS 32U
#define DLT_RINGBUFFER_SLOT_BYTES 44U

typedef struct
{
    hal_u32 write_count;
    hal_u32 overwrite_count;
    hal_u8 capacity;
    hal_u8 head;
    hal_u8 tail;
    hal_u8 count;
    hal_u8 lengths[DLT_RINGBUFFER_MAX_SLOTS];
    hal_u8 slots[DLT_RINGBUFFER_MAX_SLOTS][DLT_RINGBUFFER_SLOT_BYTES];
} dlt_ringbuffer;

hal_status dlt_ringbuffer_init(dlt_ringbuffer *ring, hal_u8 capacity);
hal_status dlt_ringbuffer_push(dlt_ringbuffer *ring, const hal_u8 *octets, hal_u8 length);
hal_status dlt_ringbuffer_write(const hal_u8 *octets, hal_u8 length);
hal_status dlt_ringbuffer_pop(dlt_ringbuffer *ring, hal_u8 *packet_out, hal_u8 *length_out);
hal_status dlt_ringbuffer_read(
    const dlt_ringbuffer *ring,
    hal_u8 index,
    hal_u8 *packet_out,
    hal_u8 *length_out);
hal_u8 dlt_ringbuffer_count(const dlt_ringbuffer *ring);
hal_u32 dlt_ringbuffer_writes(const dlt_ringbuffer *ring);
hal_u32 dlt_ringbuffer_overwrites(const dlt_ringbuffer *ring);

#endif /* DLT_RINGBUFFER_H */
