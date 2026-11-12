#include "min_test.h"
#include "control/pid_regulator.h"

static const pid_config standard_config = {256, 128, 256, 1000U, -100, 100};
static pid_controller pid;

void setUp(void)
{
    (void)pid_init(&pid, &standard_config);
}

void tearDown(void)
{
}

static void test_pid_step_and_reset_without_derivative_kick(void)
{
    hal_i32 control = 0;

    /* First step: setpoint jump from 0 to 40 causes no derivative kick (d_term = 0). */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, pid_step(&pid, 40, 0, &control));
    TEST_ASSERT_EQUAL_INT32(60, control);
    /* Measurement rises by 10 over 1000 ms (1 s): deviation=30, P=30, I=20+15=35, D=-10 -> 55. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, pid_step(&pid, 40, 10, &control));
    TEST_ASSERT_EQUAL_INT32(55, control);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, pid_reset(&pid));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, pid_step(&pid, 0, 0, &control));
    TEST_ASSERT_EQUAL_INT32(0, control);
}

static void test_pid_zero_gains_and_collapsed_output_bounds(void)
{
    static const pid_config zero_gains = {0, 0, 0, 100U, -50, 50};
    static const pid_config tight_bounds = {256, 256, 0, 100U, 10, 10};
    hal_i32 control = 0;

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, pid_init(&pid, &zero_gains));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, pid_step(&pid, 1000, -1000, &control));
    TEST_ASSERT_EQUAL_INT32(0, control);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, pid_init(&pid, &tight_bounds));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, pid_step(&pid, -500, 500, &control));
    TEST_ASSERT_EQUAL_INT32(10, control);
}

static void test_pid_saturates_extreme_gains_and_rail_measurements(void)
{
    static const pid_config min_step = {HAL_I32_MAX, HAL_I32_MAX, HAL_I32_MAX, 1U, -500, 500};
    static const pid_config half_range_step = {0, 0, HAL_I32_MAX, 0x80000000U, -500, 500};
    static const pid_config max_step = {0, 0, HAL_I32_MAX, 0xFFFFFFFFU, -500, 500};
    hal_i32 control = 0;

    /* Extreme gains and rail-to-rail measurements must saturate without signed overflow UB. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, pid_init(&pid, &min_step));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, pid_step(&pid, HAL_I32_MAX, HAL_I32_MIN, &control));
    TEST_ASSERT_EQUAL_INT32(500, control);
    /* Second step exercises derivative on measurement across full 32-bit range at dt_ms = 1. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, pid_step(&pid, HAL_I32_MIN, HAL_I32_MAX, &control));
    TEST_ASSERT_EQUAL_INT32(-500, control);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, pid_step(&pid, HAL_I32_MAX, HAL_I32_MIN, &control));
    TEST_ASSERT_EQUAL_INT32(500, control);

    /* Large unsigned dt_ms >= 2^31 must preserve derivative sign and avoid HAL_I32_MIN / -1 UB. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, pid_init(&pid, &half_range_step));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, pid_step(&pid, 0, HAL_I32_MIN, &control));
    TEST_ASSERT_EQUAL_INT32(0, control);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, pid_step(&pid, 0, HAL_I32_MAX, &control));
    TEST_ASSERT_EQUAL_INT32(-1, control);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, pid_init(&pid, &max_step));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, pid_step(&pid, 0, HAL_I32_MIN, &control));
    TEST_ASSERT_EQUAL_INT32(0, control);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, pid_step(&pid, 0, HAL_I32_MAX, &control));
    TEST_ASSERT_EQUAL_INT32(0, control);
}

static void test_pid_rejects_invalid_config_and_null(void)
{
    static const pid_config bad_kp = {-1, 0, 0, 100U, -100, 100};
    static const pid_config bad_ki = {0, -1, 0, 100U, -100, 100};
    static const pid_config bad_kd = {0, 0, -1, 100U, -100, 100};
    static const pid_config bad_dt = {256, 0, 0, 0U, -100, 100};
    static const pid_config bad_limits = {256, 0, 0, 100U, 100, -100};
    pid_controller unconfigured;
    hal_i32 untouched = 23;

    unconfigured.configured = HAL_FALSE;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, pid_init(HAL_NULL, &standard_config));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, pid_init(&unconfigured, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, pid_init(&unconfigured, &bad_kp));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, pid_init(&unconfigured, &bad_ki));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, pid_init(&unconfigured, &bad_kd));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, pid_init(&unconfigured, &bad_dt));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, pid_init(&unconfigured, &bad_limits));

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, pid_reset(HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, pid_reset(&unconfigured));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, pid_step(&unconfigured, 10, 0, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, pid_step(HAL_NULL, 10, 0, &untouched));

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, pid_step(&pid, 10, 0, HAL_NULL));
    TEST_ASSERT_EQUAL_INT32(23, untouched);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_pid_step_and_reset_without_derivative_kick);
    RUN_TEST(test_pid_zero_gains_and_collapsed_output_bounds);
    RUN_TEST(test_pid_saturates_extreme_gains_and_rail_measurements);
    RUN_TEST(test_pid_rejects_invalid_config_and_null);
    return UNITY_END();
}
