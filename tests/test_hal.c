#include "hal/hal_signal.h"
#include "min_test.h"
#include "port/fake_port.h"

static const hal_signal led_high = {3U, HAL_DIR_OUT, HAL_PULL_NONE, HAL_TRUE};
static const hal_signal led_low = {4U, HAL_DIR_OUT, HAL_PULL_NONE, HAL_FALSE};
static const hal_signal button_low = {5U, HAL_DIR_IN, HAL_PULL_UP, HAL_FALSE};
static const hal_signal bad_pin = {HAL_GPIO_PIN_COUNT, HAL_DIR_OUT, HAL_PULL_NONE, HAL_TRUE};

void setUp(void)
{
    fake_port_reset();
}

void tearDown(void)
{
}

/* @trace("REQ-HAL") */
static void test_set_drives_active_level(void)
{
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hal_signal_configure(&led_high));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hal_signal_configure(&led_low));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hal_signal_set(&led_high, HAL_TRUE));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hal_signal_set(&led_low, HAL_TRUE));
    TEST_ASSERT_TRUE(fake_port_output(3U) == HAL_TRUE);
    TEST_ASSERT_TRUE(fake_port_output(4U) == HAL_FALSE); /* active low */
}

/* @trace("REQ-HAL") */
static void test_get_inverts_active_low_input(void)
{
    hal_bool active = HAL_TRUE;
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hal_signal_configure(&button_low));
    TEST_ASSERT_TRUE(fake_port_pull(5U) == HAL_PULL_UP);
    fake_port_set_input(5U, HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hal_signal_get(&button_low, &active));
    TEST_ASSERT_TRUE(active == HAL_FALSE);
    fake_port_set_input(5U, HAL_FALSE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hal_signal_get(&button_low, &active));
    TEST_ASSERT_TRUE(active == HAL_TRUE);
}

/* @trace("REQ-HAL") */
static void test_all_pins_roundtrip(void)
{
    hal_u8 pin;
    hal_bool high = HAL_FALSE;
    for (pin = 0U; pin < HAL_GPIO_PIN_COUNT; pin++)
    {
        TEST_ASSERT_EQUAL_STATUS(HAL_OK, hal_gpio_configure(pin, HAL_DIR_OUT, HAL_PULL_NONE));
        TEST_ASSERT_EQUAL_STATUS(HAL_OK, hal_gpio_write(pin, HAL_TRUE));
        TEST_ASSERT_EQUAL_STATUS(HAL_OK, hal_gpio_read(pin, &high));
        TEST_ASSERT_TRUE(high == HAL_TRUE);
    }
}

/* @trace("REQ-HAL") */
static void test_rejects_invalid_use(void)
{
    hal_bool active = HAL_TRUE;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_PIN, hal_signal_configure(&bad_pin));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_PIN, hal_signal_set(&bad_pin, HAL_TRUE));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, hal_signal_configure(0));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, hal_signal_set(0, HAL_TRUE));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, hal_signal_get(0, &active));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, hal_signal_get(&button_low, 0));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, hal_signal_set(&button_low, HAL_TRUE)); /* input */
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_PIN, hal_signal_set(&led_high, HAL_TRUE));   /* unconfigured */
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_PIN, hal_signal_get(&button_low, &active));  /* unconfigured */
    TEST_ASSERT_TRUE(active == HAL_TRUE);                                         /* untouched */
}

/* @trace("REQ-HAL") */
static void test_faulty_pin_reports_error(void)
{
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hal_signal_configure(&led_high));
    fake_port_set_fault(3U, HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_PIN, hal_signal_set(&led_high, HAL_TRUE));
    TEST_ASSERT_TRUE(fake_port_output(3U) == HAL_FALSE);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_set_drives_active_level);
    RUN_TEST(test_get_inverts_active_low_input);
    RUN_TEST(test_all_pins_roundtrip);
    RUN_TEST(test_rejects_invalid_use);
    RUN_TEST(test_faulty_pin_reports_error);
    return UNITY_END();
}
