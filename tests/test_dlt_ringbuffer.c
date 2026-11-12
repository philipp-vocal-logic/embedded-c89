#include "min_test.h"
#include "service/dlt_logger.h"
#include "service/dlt_ringbuffer.h"

static dlt_ringbuffer ring;

void setUp(void)
{
    (void)dlt_ringbuffer_init(&ring, 4U);
}

void tearDown(void)
{
}

static void test_dlt_ringbuffer_logs_reads_and_pops_packets(void)
{
    static const hal_u8 ecu_id[DLT_ID_LENGTH] = {(hal_u8)'E', (hal_u8)'C', (hal_u8)'U', (hal_u8)'1'};
    static const hal_u8 app_id[DLT_ID_LENGTH] = {(hal_u8)'A', (hal_u8)'P', (hal_u8)'P', (hal_u8)'1'};
    static const hal_u8 ctx_id[DLT_ID_LENGTH] = {(hal_u8)'S', (hal_u8)'T', (hal_u8)'A', (hal_u8)'T'};
    static const dlt_output_config outputs[1] = {
        {DLT_INTERFACE_RINGBUFFER, DLT_SEVERITY_VERBOSE, HAL_NULL}};
    static const hal_i32 arguments[1] = {7};
    dlt_ringbuffer other_ring;
    dlt_logger logger;
    hal_u8 packet[DLT_RINGBUFFER_SLOT_BYTES];
    hal_u8 length = 0U;

    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_logger_init(&logger, ecu_id, app_id, ctx_id, outputs, 1U, &ring));
    /* Initializing a second ringbuffer must not hijack logger's bound ringbuffer sink. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_init(&other_ring, 4U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_logger_log(&logger, DLT_SEVERITY_INFO, 50U, 0x0102U, arguments, 1U));
    TEST_ASSERT_EQUAL_UINT8(0U, dlt_ringbuffer_count(&other_ring));
    TEST_ASSERT_EQUAL_UINT8(1U, dlt_ringbuffer_count(&ring));
    TEST_ASSERT_EQUAL_UINT32(1U, dlt_ringbuffer_writes(&ring));
    TEST_ASSERT_EQUAL_UINT32(0U, dlt_ringbuffer_overwrites(&ring));

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_read(&ring, 0U, packet, &length));
    TEST_ASSERT_EQUAL_UINT8(30U, length);
    TEST_ASSERT_EQUAL_UINT8(0x35U, packet[0]);
    TEST_ASSERT_EQUAL_UINT8(30U, packet[3]);
    TEST_ASSERT_EQUAL_UINT8(7U, packet[26]);
    TEST_ASSERT_EQUAL_UINT8(1U, dlt_ringbuffer_count(&ring));

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_pop(&ring, packet, &length));
    TEST_ASSERT_EQUAL_UINT8(30U, length);
    TEST_ASSERT_EQUAL_UINT8(0U, dlt_ringbuffer_count(&ring));
}

static void test_dlt_ringbuffer_full_slot_and_zero_padding(void)
{
    hal_u8 max_packet[DLT_RINGBUFFER_SLOT_BYTES];
    hal_u8 short_packet[1] = {0xAAU};
    hal_u8 out_packet[DLT_RINGBUFFER_SLOT_BYTES];
    hal_u8 out_length = 0U;
    hal_u8 index;

    for (index = 0U; index < DLT_RINGBUFFER_SLOT_BYTES; index++)
    {
        max_packet[index] = (hal_u8)(index + 1U);
    }
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_init(&ring, 1U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_ringbuffer_push(&ring, max_packet, DLT_RINGBUFFER_SLOT_BYTES));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_pop(&ring, out_packet, &out_length));
    TEST_ASSERT_EQUAL_UINT8(DLT_RINGBUFFER_SLOT_BYTES, out_length);
    TEST_ASSERT_EQUAL_UINT8(DLT_RINGBUFFER_SLOT_BYTES, out_packet[DLT_RINGBUFFER_SLOT_BYTES - 1U]);

    /* Pushing a 1-byte packet into the same slot zeroes remaining bytes. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_push(&ring, short_packet, 1U));
    TEST_ASSERT_EQUAL_UINT8(0U, ring.slots[0][1]);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_pop(&ring, out_packet, &out_length));
    TEST_ASSERT_EQUAL_UINT8(1U, out_length);
    TEST_ASSERT_EQUAL_UINT8(0xAAU, out_packet[0]);
}

static void test_dlt_ringbuffer_overwrite_oldest(void)
{
    hal_u8 out_packet[DLT_RINGBUFFER_SLOT_BYTES];
    hal_u8 out_length = 0U;
    hal_u8 step;

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_init(&ring, 3U));
    for (step = 1U; step <= 5U; step++)
    {
        TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_push(&ring, &step, 1U));
    }
    TEST_ASSERT_EQUAL_UINT8(3U, dlt_ringbuffer_count(&ring));
    TEST_ASSERT_EQUAL_UINT32(5U, dlt_ringbuffer_writes(&ring));
    TEST_ASSERT_EQUAL_UINT32(2U, dlt_ringbuffer_overwrites(&ring));

    /* Oldest surviving packets are 3, 4, 5 in chronological order. */
    for (step = 0U; step < 3U; step++)
    {
        TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_read(&ring, step, out_packet, &out_length));
        TEST_ASSERT_EQUAL_UINT8((hal_u8)(step + 3U), out_packet[0]);
    }
    for (step = 0U; step < 3U; step++)
    {
        TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_pop(&ring, out_packet, &out_length));
        TEST_ASSERT_EQUAL_UINT8((hal_u8)(step + 3U), out_packet[0]);
    }
    TEST_ASSERT_EQUAL_UINT8(0U, dlt_ringbuffer_count(&ring));

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_init(&ring, DLT_RINGBUFFER_MAX_SLOTS));
    for (step = 0U; step < (hal_u8)(DLT_RINGBUFFER_MAX_SLOTS + 4U); step++)
    {
        TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_push(&ring, &step, 1U));
    }
    TEST_ASSERT_EQUAL_UINT8(DLT_RINGBUFFER_MAX_SLOTS, dlt_ringbuffer_count(&ring));
    TEST_ASSERT_EQUAL_UINT32(4U, dlt_ringbuffer_overwrites(&ring));
}

static void test_dlt_ringbuffer_rejects_invalid_capacity_and_bounds(void)
{
    hal_u8 sample = 0x55U;
    hal_u8 out_packet[DLT_RINGBUFFER_SLOT_BYTES];
    hal_u8 out_length = 0U;

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_ringbuffer_init(HAL_NULL, 4U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_ringbuffer_init(&ring, 0U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, dlt_ringbuffer_init(&ring, (hal_u8)(DLT_RINGBUFFER_MAX_SLOTS + 1U)));

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_ringbuffer_push(HAL_NULL, &sample, 1U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_ringbuffer_push(&ring, &sample, 1U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_ringbuffer_pop(&ring, out_packet, &out_length));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_ringbuffer_read(&ring, 0U, out_packet, &out_length));
    TEST_ASSERT_EQUAL_UINT8(0U, dlt_ringbuffer_count(HAL_NULL));
    TEST_ASSERT_EQUAL_UINT8(0U, dlt_ringbuffer_count(&ring));
    TEST_ASSERT_EQUAL_UINT32(0U, dlt_ringbuffer_writes(HAL_NULL));
    TEST_ASSERT_EQUAL_UINT32(0U, dlt_ringbuffer_writes(&ring));
    TEST_ASSERT_EQUAL_UINT32(0U, dlt_ringbuffer_overwrites(HAL_NULL));
    TEST_ASSERT_EQUAL_UINT32(0U, dlt_ringbuffer_overwrites(&ring));

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_init(&ring, 2U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_ringbuffer_push(&ring, HAL_NULL, 1U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_ringbuffer_push(&ring, &sample, 0U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG,
        dlt_ringbuffer_push(&ring, &sample, (hal_u8)(DLT_RINGBUFFER_SLOT_BYTES + 1U)));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_EMPTY, dlt_ringbuffer_pop(&ring, out_packet, &out_length));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_EMPTY, dlt_ringbuffer_read(&ring, 0U, out_packet, &out_length));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_ringbuffer_pop(&ring, HAL_NULL, &out_length));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_ringbuffer_pop(&ring, out_packet, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_ringbuffer_read(&ring, 0U, HAL_NULL, &out_length));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_ringbuffer_read(&ring, 0U, out_packet, HAL_NULL));

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_push(&ring, &sample, 1U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_RANGE, dlt_ringbuffer_read(&ring, 1U, out_packet, &out_length));

    ring.capacity = 99U;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_ringbuffer_push(&ring, &sample, 1U));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_dlt_ringbuffer_logs_reads_and_pops_packets);
    RUN_TEST(test_dlt_ringbuffer_full_slot_and_zero_padding);
    RUN_TEST(test_dlt_ringbuffer_overwrite_oldest);
    RUN_TEST(test_dlt_ringbuffer_rejects_invalid_capacity_and_bounds);
    return UNITY_END();
}
