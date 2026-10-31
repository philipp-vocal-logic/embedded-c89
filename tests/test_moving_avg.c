#include "min_test.h"
#include "support/moving_avg.h"

static moving_avg avg;

void setUp(void)
{
    (void)moving_avg_init(&avg, 3U);
}

void tearDown(void)
{
}

/* @trace("REQ-MOVING-AVG") */
static void test_moving_avg_good_cases(void)
{
    hal_i32 out = 0;

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_step(&avg, 30, &out));
    TEST_ASSERT_EQUAL_INT32(30, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_step(&avg, 60, &out));
    TEST_ASSERT_EQUAL_INT32(45, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_step(&avg, 90, &out));
    TEST_ASSERT_EQUAL_INT32(60, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_step(&avg, 120, &out));
    TEST_ASSERT_EQUAL_INT32(90, out);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_reset(&avg));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_step(&avg, -15, &out));
    TEST_ASSERT_EQUAL_INT32(-15, out);
}

/* @trace("REQ-MOVING-AVG") */
static void test_moving_avg_edge_cases(void)
{
    hal_i32 out = 0;

    /* Window = 1 passes each sample through unchanged. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_init(&avg, 1U));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_step(&avg, HAL_I32_MIN, &out));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MIN, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_step(&avg, HAL_I32_MAX, &out));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, out);

    /* Mixed-sign truncation toward zero: (-5 + 2 + 2) / 3 = 0 and (5 - 2 - 2) / 3 = 0. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_init(&avg, 3U));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_step(&avg, -5, &out));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_step(&avg, 2, &out));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_step(&avg, 2, &out));
    TEST_ASSERT_EQUAL_INT32(0, out);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_init(&avg, 3U));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_step(&avg, 5, &out));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_step(&avg, -2, &out));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_step(&avg, -2, &out));
    TEST_ASSERT_EQUAL_INT32(0, out);
}

/* @trace("REQ-MOVING-AVG") */
static void test_moving_avg_worst_cases(void)
{
    hal_u8 step;
    hal_i32 out = 0;

    /* Saturation recovery: full window of HAL_I32_MAX then zeros must recover to 0. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_init(&avg, MOVING_AVG_MAX_WIN));
    for (step = 0U; step < MOVING_AVG_MAX_WIN; step++)
    {
        TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_step(&avg, HAL_I32_MAX, &out));
        TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, out);
    }
    for (step = 0U; step < MOVING_AVG_MAX_WIN; step++)
    {
        TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_step(&avg, 0, &out));
    }
    TEST_ASSERT_EQUAL_INT32(0, out);

    /* Repeated HAL_I32_MIN must average to HAL_I32_MIN without overflow or halving. */
    for (step = 0U; step < MOVING_AVG_MAX_WIN; step++)
    {
        TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_step(&avg, HAL_I32_MIN, &out));
    }
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MIN, out);
}

/* @trace("REQ-MOVING-AVG") */
static void test_moving_avg_failure_cases(void)
{
    hal_i32 untouched = 88;

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, moving_avg_init(HAL_NULL, 3U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, moving_avg_init(&avg, 0U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG,
                             moving_avg_init(&avg, (hal_u8)(MOVING_AVG_MAX_WIN + 1U)));

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, moving_avg_reset(HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, moving_avg_reset(&avg));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, moving_avg_step(&avg, 10, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, moving_avg_step(HAL_NULL, 10, &untouched));

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, moving_avg_init(&avg, 2U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, moving_avg_step(&avg, 10, HAL_NULL));
    avg.window = 99U;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, moving_avg_reset(&avg));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, moving_avg_step(&avg, 10, &untouched));
    TEST_ASSERT_EQUAL_INT32(88, untouched);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_moving_avg_good_cases);
    RUN_TEST(test_moving_avg_edge_cases);
    RUN_TEST(test_moving_avg_worst_cases);
    RUN_TEST(test_moving_avg_failure_cases);
    return UNITY_END();
}
