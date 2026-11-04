#include "min_test.h"
#include "control/debounce_filter.h"

static debounce_filter filter;

void setUp(void)
{
    (void)debounce_init(&filter, 3U, HAL_FALSE);
}

void tearDown(void)
{
}

/* @trace("REQ-DEBOUNCE") */
static void test_debounce_filter_good_cases(void)
{
    hal_bool stable = HAL_TRUE;

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, debounce_step(&filter, HAL_TRUE, &stable));
    TEST_ASSERT_TRUE(stable == HAL_FALSE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, debounce_step(&filter, HAL_TRUE, &stable));
    TEST_ASSERT_TRUE(stable == HAL_FALSE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, debounce_step(&filter, HAL_TRUE, &stable));
    TEST_ASSERT_TRUE(stable == HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, debounce_step(&filter, HAL_TRUE, &stable));
    TEST_ASSERT_TRUE(stable == HAL_TRUE);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, debounce_step(&filter, HAL_FALSE, &stable));
    TEST_ASSERT_TRUE(stable == HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, debounce_reset(&filter));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, debounce_step(&filter, HAL_FALSE, &stable));
    TEST_ASSERT_TRUE(stable == HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, debounce_step(&filter, HAL_FALSE, &stable));
    TEST_ASSERT_TRUE(stable == HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, debounce_step(&filter, HAL_FALSE, &stable));
    TEST_ASSERT_TRUE(stable == HAL_FALSE);
}

/* @trace("REQ-DEBOUNCE") */
static void test_debounce_filter_edge_cases(void)
{
    hal_bool stable = HAL_FALSE;

    /* Single-sample window switches immediately; non-boolean truthy inputs normalize. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, debounce_init(&filter, 1U, (hal_bool)7U));
    TEST_ASSERT_TRUE(filter.stable_level == HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, debounce_step(&filter, HAL_FALSE, &stable));
    TEST_ASSERT_TRUE(stable == HAL_FALSE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, debounce_step(&filter, (hal_bool)9U, &stable));
    TEST_ASSERT_TRUE(stable == HAL_TRUE);
}

/* @trace("REQ-DEBOUNCE") */
static void test_debounce_filter_failure_cases(void)
{
    hal_bool untouched = HAL_TRUE;

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, debounce_init(HAL_NULL, 3U, HAL_FALSE));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, debounce_init(&filter, 0U, HAL_FALSE));

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, debounce_reset(HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, debounce_reset(&filter));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, debounce_step(&filter, HAL_TRUE, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, debounce_step(HAL_NULL, HAL_TRUE, &untouched));

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, debounce_init(&filter, 3U, HAL_FALSE));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, debounce_step(&filter, HAL_TRUE, HAL_NULL));
    TEST_ASSERT_TRUE(untouched == HAL_TRUE);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_debounce_filter_good_cases);
    RUN_TEST(test_debounce_filter_edge_cases);
    RUN_TEST(test_debounce_filter_failure_cases);
    return UNITY_END();
}
