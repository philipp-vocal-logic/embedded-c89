#include "min_test.h"
#include "control/moving_average.h"

static moving_average filter;

void setUp(void)
{
    (void)moving_average_init(&filter, 3U);
}

void tearDown(void)
{
}

static void test_moving_average_computes_sliding_mean_and_resets(void)
{
    hal_i32 out = 0;

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_step(&filter, 30, &out));
    TEST_ASSERT_EQUAL_INT32(30, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_step(&filter, 60, &out));
    TEST_ASSERT_EQUAL_INT32(45, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_step(&filter, 90, &out));
    TEST_ASSERT_EQUAL_INT32(60, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_step(&filter, 120, &out));
    TEST_ASSERT_EQUAL_INT32(90, out);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_reset(&filter));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_step(&filter, -15, &out));
    TEST_ASSERT_EQUAL_INT32(-15, out);
}

static void test_moving_average_unit_window_and_truncation_toward_zero(void)
{
    hal_i32 out = 0;

    /* Window = 1 passes each sample through unchanged. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_init(&filter, 1U));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_step(&filter, HAL_I32_MIN, &out));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MIN, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_step(&filter, HAL_I32_MAX, &out));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, out);

    /* Mixed-sign truncation toward zero: (-5 + 2 + 2) / 3 = 0 and (5 - 2 - 2) / 3 = 0. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_init(&filter, 3U));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_step(&filter, -5, &out));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_step(&filter, 2, &out));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_step(&filter, 2, &out));
    TEST_ASSERT_EQUAL_INT32(0, out);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_init(&filter, 3U));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_step(&filter, 5, &out));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_step(&filter, -2, &out));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_step(&filter, -2, &out));
    TEST_ASSERT_EQUAL_INT32(0, out);
}

static void test_moving_average_recovers_from_rail_saturation_without_drift(void)
{
    hal_u8 step;
    hal_i32 out = 0;

    /* Saturation recovery: full window of HAL_I32_MAX then zeros must recover to 0. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_init(&filter, MOVING_AVERAGE_MAX_WINDOW));
    for (step = 0U; step < MOVING_AVERAGE_MAX_WINDOW; step++)
    {
        TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_step(&filter, HAL_I32_MAX, &out));
        TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, out);
    }
    for (step = 0U; step < MOVING_AVERAGE_MAX_WINDOW; step++)
    {
        TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_step(&filter, 0, &out));
    }
    TEST_ASSERT_EQUAL_INT32(0, out);

    /* Repeated HAL_I32_MIN must average to HAL_I32_MIN without overflow or halving. */
    for (step = 0U; step < MOVING_AVERAGE_MAX_WINDOW; step++)
    {
        TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_average_step(&filter, HAL_I32_MIN, &out));
    }
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MIN, out);
}

static void test_moving_average_rejects_invalid_window_and_null(void)
{
    moving_average unconfigured;
    hal_i32 untouched = 88;

    unconfigured.window = 0U;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, moving_average_init(HAL_NULL, 3U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, moving_average_init(&unconfigured, 0U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, moving_average_init(&unconfigured, (hal_u8)(MOVING_AVERAGE_MAX_WINDOW + 1U)));

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, moving_average_reset(HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, moving_average_reset(&unconfigured));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, moving_average_step(&unconfigured, 10, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, moving_average_step(HAL_NULL, 10, &untouched));

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, moving_average_step(&filter, 10, HAL_NULL));
    filter.window = 99U;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, moving_average_reset(&filter));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, moving_average_step(&filter, 10, &untouched));
    TEST_ASSERT_EQUAL_INT32(88, untouched);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_moving_average_computes_sliding_mean_and_resets);
    RUN_TEST(test_moving_average_unit_window_and_truncation_toward_zero);
    RUN_TEST(test_moving_average_recovers_from_rail_saturation_without_drift);
    RUN_TEST(test_moving_average_rejects_invalid_window_and_null);
    return UNITY_END();
}
