#include "min_test.h"
#include "control/hysteresis_regulator.h"

static hysteresis_regulator regulator;

void setUp(void)
{
    (void)hysteresis_init(&regulator, 20, 80, HAL_FALSE);
}

void tearDown(void)
{
}

static void test_hysteresis_switches_at_thresholds_and_holds_deadzone(void)
{
    hal_bool active = HAL_TRUE;

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hysteresis_step(&regulator, 50, &active));
    TEST_ASSERT_TRUE(active == HAL_FALSE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hysteresis_step(&regulator, 85, &active));
    TEST_ASSERT_TRUE(active == HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hysteresis_step(&regulator, 50, &active));
    TEST_ASSERT_TRUE(active == HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hysteresis_step(&regulator, 15, &active));
    TEST_ASSERT_TRUE(active == HAL_FALSE);
}

static void test_hysteresis_exact_threshold_equality_and_zero_deadzone(void)
{
    hal_bool active = HAL_FALSE;

    /* Exact threshold values trigger transitions; non-boolean truthy init normalizes. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hysteresis_init(&regulator, 20, 80, (hal_bool)5U));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hysteresis_step(&regulator, 50, &active));
    TEST_ASSERT_TRUE(active == HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hysteresis_step(&regulator, 20, &active));
    TEST_ASSERT_TRUE(active == HAL_FALSE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hysteresis_step(&regulator, 80, &active));
    TEST_ASSERT_TRUE(active == HAL_TRUE);

    /* Zero dead-zone (low_edge == high_edge): high_edge takes precedence at equality. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hysteresis_init(&regulator, 0, 0, HAL_FALSE));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hysteresis_step(&regulator, 0, &active));
    TEST_ASSERT_TRUE(active == HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hysteresis_step(&regulator, -1, &active));
    TEST_ASSERT_TRUE(active == HAL_FALSE);
}

static void test_hysteresis_switches_across_rail_thresholds(void)
{
    hal_bool active = HAL_FALSE;

    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, hysteresis_init(&regulator, HAL_I32_MIN + 1, HAL_I32_MAX - 1, HAL_FALSE));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hysteresis_step(&regulator, 0, &active));
    TEST_ASSERT_TRUE(active == HAL_FALSE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hysteresis_step(&regulator, HAL_I32_MAX, &active));
    TEST_ASSERT_TRUE(active == HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hysteresis_step(&regulator, HAL_I32_MIN + 2, &active));
    TEST_ASSERT_TRUE(active == HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hysteresis_step(&regulator, HAL_I32_MIN, &active));
    TEST_ASSERT_TRUE(active == HAL_FALSE);
}

static void test_hysteresis_rejects_inverted_thresholds_and_null(void)
{
    hysteresis_regulator unconfigured;
    hal_bool untouched = HAL_TRUE;

    unconfigured.configured = HAL_FALSE;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, hysteresis_init(HAL_NULL, 20, 80, HAL_FALSE));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, hysteresis_init(&unconfigured, 90, 80, HAL_FALSE));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, hysteresis_step(&unconfigured, 50, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, hysteresis_step(HAL_NULL, 50, &untouched));

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, hysteresis_step(&regulator, 50, HAL_NULL));
    TEST_ASSERT_TRUE(untouched == HAL_TRUE);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_hysteresis_switches_at_thresholds_and_holds_deadzone);
    RUN_TEST(test_hysteresis_exact_threshold_equality_and_zero_deadzone);
    RUN_TEST(test_hysteresis_switches_across_rail_thresholds);
    RUN_TEST(test_hysteresis_rejects_inverted_thresholds_and_null);
    return UNITY_END();
}
