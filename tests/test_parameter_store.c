#include "min_test.h"
#include "support/parameter_store.h"

static const parameter_specification valid_specifications[2] = {
    {1U, -50, 50, 0},
    {2U, 10, 100, 25}};
static parameter_store store;

void setUp(void)
{
    (void)parameter_store_init(&store, valid_specifications, 2U);
}

void tearDown(void)
{
}

/* @trace("REQ-PARAM") */
static void test_parameter_store_good_cases(void)
{
    hal_i32 setting = 0;

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, parameter_store_verify(&store));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, parameter_store_get(&store, 1U, &setting));
    TEST_ASSERT_EQUAL_INT32(0, setting);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, parameter_store_get(&store, 2U, &setting));
    TEST_ASSERT_EQUAL_INT32(25, setting);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, parameter_store_set(&store, 1U, -20));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, parameter_store_get(&store, 1U, &setting));
    TEST_ASSERT_EQUAL_INT32(-20, setting);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, parameter_store_reset(&store));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, parameter_store_get(&store, 1U, &setting));
    TEST_ASSERT_EQUAL_INT32(0, setting);
}

/* @trace("REQ-PARAM") */
static void test_parameter_store_edge_cases(void)
{
    hal_i32 setting = 0;

    /* Exact lower and upper boundary settings are accepted. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, parameter_store_set(&store, 1U, -50));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, parameter_store_get(&store, 1U, &setting));
    TEST_ASSERT_EQUAL_INT32(-50, setting);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, parameter_store_set(&store, 1U, 50));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, parameter_store_get(&store, 1U, &setting));
    TEST_ASSERT_EQUAL_INT32(50, setting);
}

/* @trace("REQ-PARAM") */
static void test_parameter_store_worst_cases(void)
{
    static const parameter_specification max_specifications[PARAMETER_MAX_COUNT] = {
        {10U, HAL_I32_MIN, HAL_I32_MAX, HAL_I32_MIN},
        {20U, HAL_I32_MIN, HAL_I32_MAX, HAL_I32_MAX},
        {30U, -1000, 1000, 0},
        {40U, 0, 0, 0},
        {50U, -1, 1, -1},
        {60U, -1, 1, 1},
        {70U, 100, 200, 150},
        {80U, -200, -100, -150}};
    hal_i32 setting = 0;

    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, parameter_store_init(&store, max_specifications, PARAMETER_MAX_COUNT));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, parameter_store_set(&store, 10U, HAL_I32_MAX));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, parameter_store_set(&store, 20U, HAL_I32_MIN));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, parameter_store_get(&store, 10U, &setting));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, setting);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, parameter_store_get(&store, 20U, &setting));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MIN, setting);

    /* Bit-flip in RAM settings is caught by CRC-16-CCITT and recovered by reset. */
    store.settings[3] = 1;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_CRC, parameter_store_verify(&store));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_CRC, parameter_store_get(&store, 10U, &setting));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_CRC, parameter_store_set(&store, 10U, 0));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, parameter_store_reset(&store));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, parameter_store_verify(&store));
}

/* @trace("REQ-PARAM") */
static void test_parameter_store_failure_cases(void)
{
    static const parameter_specification duplicate_specifications[2] = {
        {1U, 0, 10, 5},
        {1U, 0, 10, 5}};
    static const parameter_specification low_default[1] = {{1U, 0, 10, -5}};
    static const parameter_specification high_default[1] = {{1U, 0, 10, 20}};
    hal_i32 untouched = 91;

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, parameter_store_init(HAL_NULL, valid_specifications, 2U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, parameter_store_init(&store, HAL_NULL, 2U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, parameter_store_init(&store, valid_specifications, 0U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG,
        parameter_store_init(&store, valid_specifications, (hal_u8)(PARAMETER_MAX_COUNT + 1U)));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, parameter_store_init(&store, duplicate_specifications, 2U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, parameter_store_init(&store, low_default, 1U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, parameter_store_init(&store, high_default, 1U));

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, parameter_store_verify(HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, parameter_store_verify(&store));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, parameter_store_reset(&store));
    store.specifications = valid_specifications;
    store.count = 0U;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, parameter_store_verify(&store));
    store.count = 99U;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, parameter_store_verify(&store));

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, parameter_store_init(&store, valid_specifications, 2U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, parameter_store_get(&store, 1U, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, parameter_store_get(&store, 99U, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, parameter_store_set(&store, 99U, 0));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_RANGE, parameter_store_set(&store, 1U, -51));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_RANGE, parameter_store_set(&store, 1U, 51));
    TEST_ASSERT_EQUAL_INT32(91, untouched);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_parameter_store_good_cases);
    RUN_TEST(test_parameter_store_edge_cases);
    RUN_TEST(test_parameter_store_worst_cases);
    RUN_TEST(test_parameter_store_failure_cases);
    return UNITY_END();
}
