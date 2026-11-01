#include "min_test.h"
#include "support/median3_filter.h"

static median3_filter filter;

void setUp(void)
{
    (void)median3_init(&filter);
}

void tearDown(void)
{
}

/* @trace("REQ-MEDIAN3") */
static void test_median3_filter_good_cases(void)
{
    hal_i32 out = 0;

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&filter, 100, &out));
    TEST_ASSERT_EQUAL_INT32(100, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&filter, 100, &out));
    TEST_ASSERT_EQUAL_INT32(100, out);
    /* Single-sample impulse 9999 is rejected. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&filter, 9999, &out));
    TEST_ASSERT_EQUAL_INT32(100, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&filter, 102, &out));
    TEST_ASSERT_EQUAL_INT32(102, out);
}

/* @trace("REQ-MEDIAN3") */
static void test_median3_filter_edge_cases(void)
{
    hal_i32 out = 0;

    /* Duplicate values and reset behaviour. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&filter, 5, &out));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&filter, -5, &out));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&filter, 5, &out));
    TEST_ASSERT_EQUAL_INT32(5, out);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_reset(&filter));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&filter, -50, &out));
    TEST_ASSERT_EQUAL_INT32(-50, out);
}

/* @trace("REQ-MEDIAN3") */
static void test_median3_filter_worst_cases(void)
{
    hal_i32 out = 0;

    /* Rail-to-rail spikes between HAL_I32_MIN and HAL_I32_MAX. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&filter, 0, &out));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&filter, HAL_I32_MAX, &out));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&filter, HAL_I32_MIN, &out));
    TEST_ASSERT_EQUAL_INT32(0, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, median3_step(&filter, HAL_I32_MAX, &out));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, out);
}

/* @trace("REQ-MEDIAN3") */
static void test_median3_filter_failure_cases(void)
{
    median3_filter unconfigured_filter = {{0, 0}, 0U, HAL_FALSE};
    hal_i32 untouched = 19;

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, median3_init(HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, median3_reset(HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, median3_reset(&unconfigured_filter));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, median3_step(HAL_NULL, 10, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, median3_step(&unconfigured_filter, 10, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, median3_step(&filter, 10, HAL_NULL));
    filter.count = 3U;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, median3_step(&filter, 10, &untouched));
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
