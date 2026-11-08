#include "min_test.h"
#include "support/dsp_math.h"

void setUp(void)
{
}

void tearDown(void)
{
}

static void test_dsp_saturating_add_subtract_and_absolute(void)
{
    TEST_ASSERT_EQUAL_INT32(350, dsp_saturating_add(100, 250));
    TEST_ASSERT_EQUAL_INT32(-350, dsp_saturating_add(-100, -250));
    TEST_ASSERT_EQUAL_INT32(0, dsp_saturating_add(0, 0));

    TEST_ASSERT_EQUAL_INT32(150, dsp_saturating_subtract(250, 100));
    TEST_ASSERT_EQUAL_INT32(-150, dsp_saturating_subtract(100, 250));
    TEST_ASSERT_EQUAL_INT32(0, dsp_saturating_subtract(0, 0));

    TEST_ASSERT_EQUAL_INT32(42, dsp_saturating_absolute(-42));
    TEST_ASSERT_EQUAL_INT32(42, dsp_saturating_absolute(42));
    TEST_ASSERT_EQUAL_INT32(0, dsp_saturating_absolute(0));
}

static void test_dsp_saturating_multiply_and_q8(void)
{
    TEST_ASSERT_EQUAL_INT32(600, dsp_saturating_multiply(20, 30));
    TEST_ASSERT_EQUAL_INT32(-600, dsp_saturating_multiply(-20, 30));
    TEST_ASSERT_EQUAL_INT32(0, dsp_saturating_multiply(0, HAL_I32_MIN));
    TEST_ASSERT_EQUAL_INT32(0, dsp_saturating_multiply(HAL_I32_MAX, 0));

    TEST_ASSERT_EQUAL_INT32(50, dsp_saturating_multiply_q8(100, 128));
    TEST_ASSERT_EQUAL_INT32(-50, dsp_saturating_multiply_q8(-100, 128));
    TEST_ASSERT_EQUAL_INT32(0, dsp_saturating_multiply_q8(HAL_I32_MAX, 0));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MIN, dsp_saturating_multiply_q8(HAL_I32_MIN, 256));
}

static void test_dsp_clamp_deadband_and_slew_limit(void)
{
    hal_i32 output = 0;

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_clamp(25, -50, 50, &output));
    TEST_ASSERT_EQUAL_INT32(25, output);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_clamp(99, 10, 10, &output));
    TEST_ASSERT_EQUAL_INT32(10, output);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_deadband(25, 10, &output));
    TEST_ASSERT_EQUAL_INT32(15, output);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_deadband(-25, 10, &output));
    TEST_ASSERT_EQUAL_INT32(-15, output);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_deadband(10, 10, &output));
    TEST_ASSERT_EQUAL_INT32(0, output);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_deadband(-10, 10, &output));
    TEST_ASSERT_EQUAL_INT32(0, output);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_deadband(15, 0, &output));
    TEST_ASSERT_EQUAL_INT32(15, output);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_slew_limit(100, 200, 30, &output));
    TEST_ASSERT_EQUAL_INT32(130, output);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_slew_limit(100, 50, 30, &output));
    TEST_ASSERT_EQUAL_INT32(70, output);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_slew_limit(100, 200, 0, &output));
    TEST_ASSERT_EQUAL_INT32(100, output);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_slew_limit(100, 115, 30, &output));
    TEST_ASSERT_EQUAL_INT32(115, output);
}

static void test_dsp_linear_interpolate_q8(void)
{
    hal_i32 output = 0;

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_linear_interpolate_q8(100, 300, 128, &output));
    TEST_ASSERT_EQUAL_INT32(200, output);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_linear_interpolate_q8(300, 100, 64, &output));
    TEST_ASSERT_EQUAL_INT32(250, output);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_linear_interpolate_q8(100, 300, 0, &output));
    TEST_ASSERT_EQUAL_INT32(100, output);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dsp_linear_interpolate_q8(100, 300, 256, &output));
    TEST_ASSERT_EQUAL_INT32(300, output);
}

static void test_dsp_rail_to_rail_saturation(void)
{
    static const hal_i32 rails[6] = {HAL_I32_MIN, HAL_I32_MIN + 1, -256, 256, HAL_I32_MAX - 1,
                                     HAL_I32_MAX};
    hal_u8 first;
    hal_u8 second;
    hal_i32 output = 0;

    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, dsp_saturating_add(HAL_I32_MAX, 1));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MIN, dsp_saturating_add(HAL_I32_MIN, -1));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, dsp_saturating_subtract(HAL_I32_MAX, -1));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MIN, dsp_saturating_subtract(HAL_I32_MIN, 1));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, dsp_saturating_multiply(HAL_I32_MIN, -1));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MIN, dsp_saturating_multiply(HAL_I32_MAX, -2));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, dsp_saturating_absolute(HAL_I32_MIN));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, dsp_saturating_multiply_q8(HAL_I32_MIN, -256));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, dsp_saturating_multiply_q8(HAL_I32_MAX, 257));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, dsp_saturating_multiply_q8(HAL_I32_MAX, 512));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MIN, dsp_saturating_multiply_q8(HAL_I32_MIN, 512));

    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dsp_linear_interpolate_q8(HAL_I32_MIN, HAL_I32_MAX, 256, &output));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MAX, output);
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dsp_linear_interpolate_q8(HAL_I32_MAX, HAL_I32_MIN, 256, &output));
    TEST_ASSERT_EQUAL_INT32(HAL_I32_MIN, output);
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dsp_linear_interpolate_q8(HAL_I32_MIN, HAL_I32_MAX, 128, &output));
    TEST_ASSERT_EQUAL_INT32(-1, output);

    for (first = 0U; first < 6U; first++)
    {
        for (second = 0U; second < 6U; second++)
        {
            (void)dsp_saturating_add(rails[first], rails[second]);
            (void)dsp_saturating_subtract(rails[first], rails[second]);
            (void)dsp_saturating_multiply(rails[first], rails[second]);
            (void)dsp_saturating_multiply_q8(rails[first], rails[second]);
            (void)dsp_slew_limit(rails[first], rails[second], HAL_I32_MAX, &output);
        }
    }
}

static void test_dsp_rejects_invalid_bounds_and_null(void)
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

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dsp_linear_interpolate_q8(0, 100, 128, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_RANGE, dsp_linear_interpolate_q8(0, 100, -1, &untouched));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_RANGE, dsp_linear_interpolate_q8(0, 100, 257, &untouched));
    TEST_ASSERT_EQUAL_INT32(77, untouched);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_dsp_saturating_add_subtract_and_absolute);
    RUN_TEST(test_dsp_saturating_multiply_and_q8);
    RUN_TEST(test_dsp_clamp_deadband_and_slew_limit);
    RUN_TEST(test_dsp_linear_interpolate_q8);
    RUN_TEST(test_dsp_rail_to_rail_saturation);
    RUN_TEST(test_dsp_rejects_invalid_bounds_and_null);
    return UNITY_END();
}
