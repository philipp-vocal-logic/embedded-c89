#include "min_test.h"
#include "support/ring_queue.h"

static ring_queue queue;

void setUp(void)
{
    (void)ring_queue_init(&queue, 4U);
}

void tearDown(void)
{
}

static void test_ring_queue_pushes_peeks_and_pops_in_fifo_order(void)
{
    hal_i32 out = 0;

    TEST_ASSERT_EQUAL_UINT8(0U, ring_queue_count(&queue));
    TEST_ASSERT_TRUE(ring_queue_is_empty(&queue) == HAL_TRUE);
    TEST_ASSERT_TRUE(ring_queue_is_full(&queue) == HAL_FALSE);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_push(&queue, 10));
    TEST_ASSERT_TRUE(ring_queue_is_empty(&queue) == HAL_FALSE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_push(&queue, 20));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_push(&queue, 30));
    TEST_ASSERT_EQUAL_UINT8(3U, ring_queue_count(&queue));

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_peek(&queue, &out));
    TEST_ASSERT_EQUAL_INT32(10, out);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_pop(&queue, &out));
    TEST_ASSERT_EQUAL_INT32(10, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_pop(&queue, &out));
    TEST_ASSERT_EQUAL_INT32(20, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_pop(&queue, &out));
    TEST_ASSERT_EQUAL_INT32(30, out);
    TEST_ASSERT_TRUE(ring_queue_is_empty(&queue) == HAL_TRUE);
}

static void test_ring_queue_wraps_indices_and_clears(void)
{
    hal_i32 out = 0;

    /* Capacity 1 boundary and wrap-around. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_init(&queue, 1U));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_push(&queue, 42));
    TEST_ASSERT_TRUE(ring_queue_is_full(&queue) == HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_pop(&queue, &out));
    TEST_ASSERT_EQUAL_INT32(42, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_push(&queue, 84));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_pop(&queue, &out));
    TEST_ASSERT_EQUAL_INT32(84, out);

    /* Wrap head and tail across capacity 3 boundary. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_init(&queue, 3U));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_push(&queue, 1));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_push(&queue, 2));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_pop(&queue, &out));
    TEST_ASSERT_EQUAL_INT32(1, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_push(&queue, 3));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_push(&queue, 4));
    TEST_ASSERT_TRUE(ring_queue_is_full(&queue) == HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_clear(&queue));
    TEST_ASSERT_TRUE(ring_queue_is_empty(&queue) == HAL_TRUE);
}

static void test_ring_queue_sustains_full_capacity_wrap_cycles(void)
{
    hal_u8 cycle;
    hal_i32 out = 0;

    /* Full RING_QUEUE_MAX_CAPACITY fill, drain and multi-cycle wrap with extreme values. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_init(&queue, RING_QUEUE_MAX_CAPACITY));
    for (cycle = 0U; cycle < RING_QUEUE_MAX_CAPACITY; cycle++)
    {
        hal_i32 sample = ((cycle & 1U) == 0U) ? HAL_I32_MIN : HAL_I32_MAX;
        TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_push(&queue, sample));
    }
    TEST_ASSERT_TRUE(ring_queue_is_full(&queue) == HAL_TRUE);
    TEST_ASSERT_EQUAL_UINT8(RING_QUEUE_MAX_CAPACITY, ring_queue_count(&queue));

    for (cycle = 0U; cycle < 64U; cycle++)
    {
        hal_i32 expected = ((cycle & 1U) == 0U) ? HAL_I32_MIN : HAL_I32_MAX;
        TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_pop(&queue, &out));
        TEST_ASSERT_EQUAL_INT32(expected, out);
        TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_push(&queue, expected));
    }
}

static void test_ring_queue_rejects_invalid_capacity_and_bounds(void)
{
    ring_queue unconfigured = {{0}, 0U, 0U, 0U, 0U};
    hal_i32 untouched = 55;

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ring_queue_init(HAL_NULL, 4U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ring_queue_init(&unconfigured, 0U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, ring_queue_init(&unconfigured, (hal_u8)(RING_QUEUE_MAX_CAPACITY + 1U)));

    /* Operations on unconfigured queue fail with HAL_ERR_ARG. */
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ring_queue_push(&unconfigured, 1));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ring_queue_pop(&unconfigured, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ring_queue_peek(&unconfigured, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ring_queue_clear(&unconfigured));
    TEST_ASSERT_EQUAL_UINT8(0U, ring_queue_count(HAL_NULL));
    TEST_ASSERT_TRUE(ring_queue_is_empty(HAL_NULL) == HAL_TRUE);
    TEST_ASSERT_TRUE(ring_queue_is_full(HAL_NULL) == HAL_FALSE);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_init(&queue, 1U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_EMPTY, ring_queue_pop(&queue, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_EMPTY, ring_queue_peek(&queue, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ring_queue_push(&queue, 9));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_FULL, ring_queue_push(&queue, 10));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ring_queue_pop(&queue, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ring_queue_peek(&queue, HAL_NULL));
    queue.capacity = 99U;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ring_queue_push(&queue, 1));
    TEST_ASSERT_EQUAL_INT32(55, untouched);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_ring_queue_pushes_peeks_and_pops_in_fifo_order);
    RUN_TEST(test_ring_queue_wraps_indices_and_clears);
    RUN_TEST(test_ring_queue_sustains_full_capacity_wrap_cycles);
    RUN_TEST(test_ring_queue_rejects_invalid_capacity_and_bounds);
    return UNITY_END();
}
