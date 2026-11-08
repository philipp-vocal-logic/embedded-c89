#include "min_test.h"
#include "control/integrator.h"

static integrator_state integrator;

void setUp(void)
{
    (void)integrator_init(&integrator, 256, 100U, -100, 100);
}

void tearDown(void)
{
}

static void test_integrator_accumulates_rate_with_anti_windup(void)
{
    hal_i32 out = 0;

    /* 400 units/s * 1.0 (ki=256) * 100 ms / 1000 ms/s = 40. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integrator, 400, &out));
    TEST_ASSERT_EQUAL_INT32(40, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integrator, 800, &out));
    TEST_ASSERT_EQUAL_INT32(100, out);
    /* Anti-windup: immediate reversal steps down from 100, not 120. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integrator, -300, &out));
    TEST_ASSERT_EQUAL_INT32(70, out);
}

static void test_integrator_clamps_initial_and_reset_bounds(void)
{
    hal_i32 out = 0;

    /* Reset clamps initial value to [low_limit, high_limit]. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_reset(&integrator, 500));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integrator, 0, &out));
    TEST_ASSERT_EQUAL_INT32(100, out);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_reset(&integrator, -500));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integrator, 0, &out));
    TEST_ASSERT_EQUAL_INT32(-100, out);

    /* Non-zero positive lower bound clamps initial accumulator on init. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_init(&integrator, 256, 1000U, 20, 50));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integrator, 0, &out));
    TEST_ASSERT_EQUAL_INT32(20, out);
}

static void test_integrator_saturates_extreme_rates_and_rails(void)
{
    hal_i32 out = 0;

    /* Extreme rate_input * ki_q8 * dt_ms must saturate without signed overflow UB. */
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, integrator_init(&integrator, HAL_I32_MAX, 0xFFFFFFFFU, -1000, 1000));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integrator, HAL_I32_MAX, &out));
    TEST_ASSERT_EQUAL_INT32(1000, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integrator, HAL_I32_MIN, &out));
    TEST_ASSERT_EQUAL_INT32(-1000, out);

    /* Full 32-bit rail saturation at 1000 ms (1 second) time step. */
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, integrator_init(&integrator, 1024, 1000U, HAL_I32_MIN, HAL_I32_MAX));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integrator, 600000000, &out));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integrator, HAL_I32_MIN, &out));
    TEST_ASSERT_EQUAL_INT32(-1, out);
}

static void test_integrator_rejects_invalid_bounds_and_null(void)
{
    integrator_state unconfigured;
    hal_i32 untouched = 66;

    unconfigured.configured = HAL_FALSE;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_init(HAL_NULL, 256, 100U, -100, 100));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_init(&unconfigured, 0, 100U, -100, 100));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_init(&unconfigured, -1, 100U, -100, 100));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_init(&unconfigured, 256, 0U, -100, 100));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_init(&unconfigured, 256, 100U, 50, -50));

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_reset(&unconfigured, 0));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_step(&unconfigured, 5, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_reset(HAL_NULL, 0));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_step(HAL_NULL, 5, &untouched));

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_step(&integrator, 5, HAL_NULL));
    TEST_ASSERT_EQUAL_INT32(66, untouched);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_integrator_accumulates_rate_with_anti_windup);
    RUN_TEST(test_integrator_clamps_initial_and_reset_bounds);
    RUN_TEST(test_integrator_saturates_extreme_rates_and_rails);
    RUN_TEST(test_integrator_rejects_invalid_bounds_and_null);
    return UNITY_END();
}
