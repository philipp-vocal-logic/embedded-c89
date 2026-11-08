#include "min_test.h"
#include "control/ema_filter.h"

static ema_filter ema;

void setUp(void)
{
    (void)ema_filter_init(&ema, 64U);
}

void tearDown(void)
{
}

static void test_ema_filter_smooths_step_and_resets_seed(void)
{
    hal_i32 out = 0;

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ema_filter_step(&ema, 100, &out));
    TEST_ASSERT_EQUAL_INT32(100, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ema_filter_step(&ema, 200, &out));
    TEST_ASSERT_EQUAL_INT32(125, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ema_filter_step(&ema, 200, &out));
    TEST_ASSERT_EQUAL_INT32(143, out);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ema_filter_reset(&ema));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ema_filter_step(&ema, -400, &out));
    TEST_ASSERT_EQUAL_INT32(-400, out);
}

static void test_ema_filter_minimum_and_unity_alpha_bounds(void)
{
    hal_i32 out = 0;

    /* alpha_q8 = 256 (unity gain): tracks input immediately without lag. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ema_filter_init(&ema, 256U));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ema_filter_step(&ema, 10, &out));
    TEST_ASSERT_EQUAL_INT32(10, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ema_filter_step(&ema, -90, &out));
    TEST_ASSERT_EQUAL_INT32(-90, out);

    /* alpha_q8 = 1 (minimum gain): minimal step response. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ema_filter_init(&ema, 1U));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ema_filter_step(&ema, 0, &out));
    TEST_ASSERT_EQUAL_INT32(0, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ema_filter_step(&ema, 256, &out));
    TEST_ASSERT_EQUAL_INT32(1, out);
}

static void test_ema_filter_rail_to_rail_swings_without_overflow(void)
{
    hal_i32 out = 0;

    /* Full-scale rail-to-rail swing from HAL_I32_MIN to HAL_I32_MAX without overflow. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ema_filter_init(&ema, 128U));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ema_filter_step(&ema, HAL_I32_MIN, &out));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MIN, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ema_filter_step(&ema, HAL_I32_MAX, &out));
    TEST_ASSERT_EQUAL_INT32(-1, out);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ema_filter_init(&ema, 256U));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ema_filter_step(&ema, HAL_I32_MIN, &out));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ema_filter_step(&ema, HAL_I32_MAX, &out));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ema_filter_step(&ema, HAL_I32_MIN, &out));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MIN, out);
}

static void test_ema_filter_rejects_invalid_alpha_and_null(void)
{
    ema_filter unconfigured;
    hal_i32 untouched = 44;

    unconfigured.alpha_q8 = 0U;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_init(HAL_NULL, 64U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_init(&unconfigured, 0U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_init(&unconfigured, 257U));

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_reset(HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_reset(&unconfigured));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_step(&unconfigured, 100, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_step(HAL_NULL, 100, &untouched));

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_step(&ema, 100, HAL_NULL));
    ema.alpha_q8 = 300U;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_reset(&ema));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_step(&ema, 100, &untouched));
    TEST_ASSERT_EQUAL_INT32(44, untouched);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_ema_filter_smooths_step_and_resets_seed);
    RUN_TEST(test_ema_filter_minimum_and_unity_alpha_bounds);
    RUN_TEST(test_ema_filter_rail_to_rail_swings_without_overflow);
    RUN_TEST(test_ema_filter_rejects_invalid_alpha_and_null);
    return UNITY_END();
}
