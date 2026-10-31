#include "min_test.h"
#include "support/ema_filter.h"

static ema_filter ema;

void setUp(void)
{
    (void)ema_filter_init(&ema, 64U);
}

void tearDown(void)
{
}

/* @trace("REQ-EMA") */
static void test_ema_filter_good_cases(void)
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

/* @trace("REQ-EMA") */
static void test_ema_filter_edge_cases(void)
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

/* @trace("REQ-EMA") */
static void test_ema_filter_worst_cases(void)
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

/* @trace("REQ-EMA") */
static void test_ema_filter_failure_cases(void)
{
    hal_i32 untouched = 44;

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_init(HAL_NULL, 64U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_init(&ema, 0U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_init(&ema, 257U));

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_reset(HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_reset(&ema));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_step(&ema, 100, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_step(HAL_NULL, 100, &untouched));

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, ema_filter_init(&ema, 64U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_step(&ema, 100, HAL_NULL));
    ema.alpha_q8 = 300U;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_reset(&ema));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, ema_filter_step(&ema, 100, &untouched));
    TEST_ASSERT_EQUAL_INT32(44, untouched);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_ema_filter_good_cases);
    RUN_TEST(test_ema_filter_edge_cases);
    RUN_TEST(test_ema_filter_worst_cases);
    RUN_TEST(test_ema_filter_failure_cases);
    return UNITY_END();
}
