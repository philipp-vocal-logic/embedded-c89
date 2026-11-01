#include "min_test.h"
#include "support/lifo_stack.h"

static lifo_stack stack;

void setUp(void)
{
    (void)lifo_stack_init(&stack, 4U);
}

void tearDown(void)
{
}

/* @trace("REQ-STACK") */
static void test_lifo_stack_good_cases(void)
{
    hal_i32 out = 0;

    TEST_ASSERT_TRUE(lifo_stack_is_empty(&stack) == HAL_TRUE);
    TEST_ASSERT_TRUE(lifo_stack_is_full(&stack) == HAL_FALSE);
    TEST_ASSERT_EQUAL_UINT8(0U, lifo_stack_count(&stack));

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, lifo_stack_push(&stack, 100));
    TEST_ASSERT_TRUE(lifo_stack_is_empty(&stack) == HAL_FALSE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, lifo_stack_push(&stack, 200));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, lifo_stack_push(&stack, 300));
    TEST_ASSERT_EQUAL_UINT8(3U, lifo_stack_count(&stack));

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, lifo_stack_peek(&stack, &out));
    TEST_ASSERT_EQUAL_INT32(300, out);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, lifo_stack_pop(&stack, &out));
    TEST_ASSERT_EQUAL_INT32(300, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, lifo_stack_pop(&stack, &out));
    TEST_ASSERT_EQUAL_INT32(200, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, lifo_stack_pop(&stack, &out));
    TEST_ASSERT_EQUAL_INT32(100, out);
    TEST_ASSERT_TRUE(lifo_stack_is_empty(&stack) == HAL_TRUE);
}

/* @trace("REQ-STACK") */
static void test_lifo_stack_edge_cases(void)
{
    hal_i32 out = 0;

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, lifo_stack_init(&stack, 1U));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, lifo_stack_push(&stack, -7));
    TEST_ASSERT_TRUE(lifo_stack_is_full(&stack) == HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, lifo_stack_pop(&stack, &out));
    TEST_ASSERT_EQUAL_INT32(-7, out);
    TEST_ASSERT_TRUE(lifo_stack_is_empty(&stack) == HAL_TRUE);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, lifo_stack_push(&stack, 99));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, lifo_stack_clear(&stack));
    TEST_ASSERT_TRUE(lifo_stack_is_empty(&stack) == HAL_TRUE);
}

/* @trace("REQ-STACK") */
static void test_lifo_stack_worst_cases(void)
{
    hal_u8 slot;
    hal_i32 out = 0;

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, lifo_stack_init(&stack, LIFO_STACK_MAX_CAPACITY));
    for (slot = 0U; slot < LIFO_STACK_MAX_CAPACITY; slot++)
    {
        hal_i32 sample = ((slot & 1U) == 0U) ? HAL_I32_MIN : HAL_I32_MAX;
        TEST_ASSERT_EQUAL_STATUS(HAL_OK, lifo_stack_push(&stack, sample));
    }
    TEST_ASSERT_TRUE(lifo_stack_is_full(&stack) == HAL_TRUE);
    TEST_ASSERT_EQUAL_UINT8(LIFO_STACK_MAX_CAPACITY, lifo_stack_count(&stack));

    for (slot = LIFO_STACK_MAX_CAPACITY; slot > 0U; slot--)
    {
        hal_u8 top_index = (hal_u8)(slot - 1U);
        hal_i32 expected = ((top_index & 1U) == 0U) ? HAL_I32_MIN : HAL_I32_MAX;
        TEST_ASSERT_EQUAL_STATUS(HAL_OK, lifo_stack_pop(&stack, &out));
        TEST_ASSERT_EQUAL_INT32(expected, out);
    }
    TEST_ASSERT_TRUE(lifo_stack_is_empty(&stack) == HAL_TRUE);
}

/* @trace("REQ-STACK") */
static void test_lifo_stack_failure_cases(void)
{
    hal_i32 untouched = 33;

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, lifo_stack_init(HAL_NULL, 4U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, lifo_stack_init(&stack, 0U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, lifo_stack_init(&stack, (hal_u8)(LIFO_STACK_MAX_CAPACITY + 1U)));

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, lifo_stack_push(&stack, 1));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, lifo_stack_pop(&stack, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, lifo_stack_peek(&stack, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, lifo_stack_clear(&stack));
    TEST_ASSERT_EQUAL_UINT8(0U, lifo_stack_count(HAL_NULL));
    TEST_ASSERT_TRUE(lifo_stack_is_empty(HAL_NULL) == HAL_TRUE);
    TEST_ASSERT_TRUE(lifo_stack_is_full(HAL_NULL) == HAL_FALSE);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, lifo_stack_init(&stack, 1U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_EMPTY, lifo_stack_pop(&stack, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_EMPTY, lifo_stack_peek(&stack, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, lifo_stack_push(&stack, 12));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_FULL, lifo_stack_push(&stack, 13));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, lifo_stack_pop(&stack, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, lifo_stack_peek(&stack, HAL_NULL));
    stack.capacity = 99U;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, lifo_stack_push(&stack, 1));
    TEST_ASSERT_EQUAL_INT32(33, untouched);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_lifo_stack_good_cases);
    RUN_TEST(test_lifo_stack_edge_cases);
    RUN_TEST(test_lifo_stack_worst_cases);
    RUN_TEST(test_lifo_stack_failure_cases);
    return UNITY_END();
}
