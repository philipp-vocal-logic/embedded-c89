#include "min_test.h"
#include "support/dsp_math.h"

void setUp(void)
{
}

void tearDown(void)
{
}

/* @trace("REQ-MATH") */
static void test_dsp_math_good_cases(void)
{
    hal_i32 result = 0;

    TEST_ASSERT_EQUAL_INT32(350, dsp_sat_add(100, 250));
    TEST_ASSERT_EQUAL_INT32(-350, dsp_sat_add(-100, -250));
    TEST_ASSERT_EQUAL_INT32(150, dsp_sat_sub(250, 100));
    TEST_ASSERT_EQUAL_INT32(-150, dsp_sat_sub(100, 250));
    TEST_ASSERT_EQUAL_INT32(600, dsp_sat_mul(20, 30));
    TEST_ASSERT_EQUAL_INT32(-600, dsp_sat_mul(-20, 30));
    TEST_ASSERT_EQUAL_INT32(42, dsp_abs_sat(-42));
    TEST_ASSERT_EQUAL_INT32(42, dsp_abs_sat(42));
    TEST_ASSERT_EQUAL_INT32(50, dsp_mul_q8_sat(100, 128));
    TEST_ASSERT_EQUAL_INT32(-50, dsp_mul_q8_sat(-100, 128));

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_clamp(25, -50, 50, &result));
    TEST_ASSERT_EQUAL_INT32(25, result);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_deadband(25, 10, &result));
    TEST_ASSERT_EQUAL_INT32(15, result);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_deadband(-25, 10, &result));
    TEST_ASSERT_EQUAL_INT32(-15, result);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_slew_limit(100, 200, 30, &result));
    TEST_ASSERT_EQUAL_INT32(130, result);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_slew_limit(100, 50, 30, &result));
    TEST_ASSERT_EQUAL_INT32(70, result);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_lerp_q8(100, 300, 128, &result));
    TEST_ASSERT_EQUAL_INT32(200, result);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_lerp_q8(300, 100, 64, &result));
    TEST_ASSERT_EQUAL_INT32(250, result);
}

/* @trace("REQ-MATH") */
static void test_dsp_math_edge_cases(void)
{
    hal_i32 result = 0;

    TEST_ASSERT_EQUAL_INT32(0, dsp_sat_add(0, 0));
    TEST_ASSERT_EQUAL_INT32(0, dsp_sat_sub(0, 0));
    TEST_ASSERT_EQUAL_INT32(0, dsp_sat_mul(0, HAL_I32_MIN));
    TEST_ASSERT_EQUAL_INT32(0, dsp_sat_mul(HAL_I32_MAX, 0));
    TEST_ASSERT_EQUAL_INT32(0, dsp_abs_sat(0));
    TEST_ASSERT_EQUAL_INT32(0, dsp_mul_q8_sat(HAL_I32_MAX, 0));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MIN, dsp_mul_q8_sat(HAL_I32_MIN, 256));

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_clamp(99, 10, 10, &result));
    TEST_ASSERT_EQUAL_INT32(10, result);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_deadband(10, 10, &result));
    TEST_ASSERT_EQUAL_INT32(0, result);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_deadband(-10, 10, &result));
    TEST_ASSERT_EQUAL_INT32(0, result);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_deadband(15, 0, &result));
    TEST_ASSERT_EQUAL_INT32(15, result);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_slew_limit(100, 200, 0, &result));
    TEST_ASSERT_EQUAL_INT32(100, result);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_slew_limit(100, 115, 30, &result));
    TEST_ASSERT_EQUAL_INT32(115, result);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_lerp_q8(100, 300, 0, &result));
    TEST_ASSERT_EQUAL_INT32(100, result);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_lerp_q8(100, 300, 256, &result));
    TEST_ASSERT_EQUAL_INT32(300, result);
}

/* @trace("REQ-MATH") */
static void test_dsp_math_worst_cases(void)
{
    static const hal_i32 rails[6] = {HAL_I32_MIN, HAL_I32_MIN + 1, -256, 256, HAL_I32_MAX - 1,
                                     HAL_I32_MAX};
    hal_u8 first;
    hal_u8 second;
    hal_i32 result = 0;

    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, dsp_sat_add(HAL_I32_MAX, 1));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MIN, dsp_sat_add(HAL_I32_MIN, -1));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, dsp_sat_sub(HAL_I32_MAX, -1));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MIN, dsp_sat_sub(HAL_I32_MIN, 1));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, dsp_sat_mul(HAL_I32_MIN, -1));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MIN, dsp_sat_mul(HAL_I32_MAX, -2));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, dsp_abs_sat(HAL_I32_MIN));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, dsp_mul_q8_sat(HAL_I32_MIN, -256));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, dsp_mul_q8_sat(HAL_I32_MAX, 257));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, dsp_mul_q8_sat(HAL_I32_MAX, 512));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MIN, dsp_mul_q8_sat(HAL_I32_MIN, 512));

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_lerp_q8(HAL_I32_MIN, HAL_I32_MAX, 256, &result));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, result);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_lerp_q8(HAL_I32_MAX, HAL_I32_MIN, 256, &result));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MIN, result);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_lerp_q8(HAL_I32_MIN, HAL_I32_MAX, 128, &result));
    TEST_ASSERT_EQUAL_INT32(-1, result);

    for (first = 0U; first < 6U; first++)
    {
        for (second = 0U; second < 6U; second++)
        {
            (void)dsp_sat_add(rails[first], rails[second]);
            (void)dsp_sat_sub(rails[first], rails[second]);
            (void)dsp_sat_mul(rails[first], rails[second]);
            (void)dsp_mul_q8_sat(rails[first], rails[second]);
            (void)dsp_slew_limit(rails[first], rails[second], HAL_I32_MAX, &result);
        }
    }
}

/* @trace("REQ-MATH") */
static void test_dsp_math_failure_cases(void)
{
    hal_i32 untouched = 77;

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dsp_clamp(10, -5, 5, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dsp_clamp(10, 5, -5, &untouched));
    TEST_ASSERT_EQUAL_INT32(77, untouched);

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dsp_deadband(10, 5, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dsp_deadband(10, -1, &untouched));
    TEST_ASSERT_EQUAL_INT32(77, untouched);

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dsp_slew_limit(0, 10, 5, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dsp_slew_limit(0, 10, -1, &untouched));
    TEST_ASSERT_EQUAL_INT32(77, untouched);

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dsp_lerp_q8(0, 100, 128, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_RANGE, dsp_lerp_q8(0, 100, -1, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_RANGE, dsp_lerp_q8(0, 100, 257, &untouched));
    TEST_ASSERT_EQUAL_INT32(77, untouched);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_dsp_math_good_cases);
    RUN_TEST(test_dsp_math_edge_cases);
    RUN_TEST(test_dsp_math_worst_cases);
    RUN_TEST(test_dsp_math_failure_cases);
    return UNITY_END();
}
