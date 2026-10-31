#include "min_test.h"
#include "support/integrator.h"

static integrator_state integ;

void setUp(void)
{
    (void)integrator_init(&integ, 256, 10U, -100, 100);
}

void tearDown(void)
{
}

/* @trace("REQ-INTEGRATOR") */
static void test_integrator_good_cases(void)
{
    hal_i32 out = 0;

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integ, 4, &out));
    TEST_ASSERT_EQUAL_INT32(40, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integ, 8, &out));
    TEST_ASSERT_EQUAL_INT32(100, out);
    /* Anti-windup: immediate reversal steps down from 100, not 120. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integ, -3, &out));
    TEST_ASSERT_EQUAL_INT32(70, out);
}

/* @trace("REQ-INTEGRATOR") */
static void test_integrator_edge_cases(void)
{
    hal_i32 out = 0;

    /* Reset clamps initial value to [low_limit, high_limit]. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_reset(&integ, 500));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integ, 0, &out));
    TEST_ASSERT_EQUAL_INT32(100, out);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_reset(&integ, -500));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integ, 0, &out));
    TEST_ASSERT_EQUAL_INT32(-100, out);

    /* Non-zero positive lower bound clamps initial accumulator on init. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_init(&integ, 256, 1U, 20, 50));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integ, 0, &out));
    TEST_ASSERT_EQUAL_INT32(20, out);
}

/* @trace("REQ-INTEGRATOR") */
static void test_integrator_worst_cases(void)
{
    hal_i32 out = 0;

    /* Extreme rate_input * ki_q8 * dt_ms must saturate without signed overflow UB. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK,
                             integrator_init(&integ, HAL_I32_MAX, 0xFFFFFFFFU, -1000, 1000));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integ, HAL_I32_MAX, &out));
    TEST_ASSERT_EQUAL_INT32(1000, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integ, HAL_I32_MIN, &out));
    TEST_ASSERT_EQUAL_INT32(-1000, out);

    /* Full 32-bit rail saturation. */
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, integrator_init(&integ, 1024, 1000U, HAL_I32_MIN, HAL_I32_MAX));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integ, 3000000, &out));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, out);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_step(&integ, HAL_I32_MIN, &out));
    TEST_ASSERT_EQUAL_INT32(-1, out);
}

/* @trace("REQ-INTEGRATOR") */
static void test_integrator_failure_cases(void)
{
    hal_i32 untouched = 66;

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_init(HAL_NULL, 256, 10U, -100, 100));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_init(&integ, 0, 10U, -100, 100));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_init(&integ, -1, 10U, -100, 100));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_init(&integ, 256, 0U, -100, 100));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_init(&integ, 256, 10U, 50, -50));

    /* Failed init leaves integrator unconfigured. */
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_reset(&integ, 0));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_step(&integ, 5, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_reset(HAL_NULL, 0));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_step(HAL_NULL, 5, &untouched));

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, integrator_init(&integ, 256, 10U, -100, 100));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, integrator_step(&integ, 5, HAL_NULL));
    TEST_ASSERT_EQUAL_INT32(66, untouched);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_integrator_good_cases);
    RUN_TEST(test_integrator_edge_cases);
    RUN_TEST(test_integrator_worst_cases);
    RUN_TEST(test_integrator_failure_cases);
    return UNITY_END();
}
