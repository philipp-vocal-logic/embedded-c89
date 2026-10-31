#include "min_test.h"
#include "support/median3_filter.h"

static median3_filter med;

void setUp(void)
{
    (void)median3_init(&med);
}

void tearDown(void)
{
}

/* @trace("REQ-MEDIAN3") */
static void test_median3_filter_good_cases(void)
{
    hal_i32 out = 0;

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&med, 100, &out));
    TEST_ASSERT_EQUAL_INT32(100, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&med, 100, &out));
    TEST_ASSERT_EQUAL_INT32(100, out);
    /* Single-sample impulse 9999 is rejected. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&med, 9999, &out));
    TEST_ASSERT_EQUAL_INT32(100, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&med, 102, &out));
    TEST_ASSERT_EQUAL_INT32(102, out);
}

/* @trace("REQ-MEDIAN3") */
static void test_median3_filter_edge_cases(void)
{
    hal_i32 out = 0;

    /* Duplicate values and reset behaviour. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&med, 5, &out));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&med, -5, &out));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&med, 5, &out));
    TEST_ASSERT_EQUAL_INT32(5, out);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_reset(&med));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&med, -50, &out));
    TEST_ASSERT_EQUAL_INT32(-50, out);
}

/* @trace("REQ-MEDIAN3") */
static void test_median3_filter_worst_cases(void)
{
    hal_i32 out = 0;

    /* Rail-to-rail spikes between HAL_I32_MIN and HAL_I32_MAX. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&med, 0, &out));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&med, HAL_I32_MAX, &out));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&med, HAL_I32_MIN, &out));
    TEST_ASSERT_EQUAL_INT32(0, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&med, HAL_I32_MAX, &out));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, out);
}

/* @trace("REQ-MEDIAN3") */
static void test_median3_filter_failure_cases(void)
{
    median3_filter uninit = {{0, 0}, 0U, HAL_FALSE};
    hal_i32 untouched = 19;

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, median3_init(HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, median3_reset(HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, median3_reset(&uninit));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, median3_step(HAL_NULL, 10, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, median3_step(&uninit, 10, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, median3_step(&med, 10, HAL_NULL));
    med.count = 3U;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, median3_step(&med, 10, &untouched));
    TEST_ASSERT_EQUAL_INT32(19, untouched);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_median3_filter_good_cases);
    RUN_TEST(test_median3_filter_edge_cases);
    RUN_TEST(test_median3_filter_worst_cases);
    RUN_TEST(test_median3_filter_failure_cases);
    return UNITY_END();
}
