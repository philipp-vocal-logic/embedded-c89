#include "hal/hal_signal.h"
#include "hal/hal_tick.h"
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

static void test_set_drives_active_level(void)
{
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hal_signal_configure(&led_high));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hal_signal_configure(&led_low));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hal_signal_set(&led_high, HAL_TRUE));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hal_signal_set(&led_low, HAL_TRUE));
    TEST_ASSERT_TRUE(fake_port_output(3U) == HAL_TRUE);
    TEST_ASSERT_TRUE(fake_port_output(4U) == HAL_FALSE); /* active low */
}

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

static void test_rejects_invalid_use(void)
{
    hal_bool active = HAL_TRUE;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_PIN, hal_signal_configure(&bad_pin));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_PIN, hal_signal_set(&bad_pin, HAL_TRUE));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, hal_signal_configure(HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, hal_signal_set(HAL_NULL, HAL_TRUE));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, hal_signal_get(HAL_NULL, &active));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, hal_signal_get(&button_low, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, hal_signal_set(&button_low, HAL_TRUE)); /* input */
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_PIN, hal_signal_set(&led_high, HAL_TRUE));   /* unconfigured */
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_PIN, hal_signal_get(&button_low, &active));  /* unconfigured */
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, hal_gpio_read(3U, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_PIN, hal_gpio_read(HAL_GPIO_PIN_COUNT, &active));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hal_signal_configure(&button_low));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_PIN, hal_gpio_write(button_low.pin, HAL_TRUE));
    TEST_ASSERT_TRUE(active == HAL_TRUE); /* untouched */
}

static void test_signal_rejects_faulty_pin(void)
{
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, hal_signal_configure(&led_high));
    fake_port_set_fault(3U, HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_PIN, hal_signal_set(&led_high, HAL_TRUE));
    TEST_ASSERT_TRUE(fake_port_output(3U) == HAL_FALSE);
}

static void test_fake_port_bounds_and_tick_reset(void)
{
    fake_port_set_input(HAL_GPIO_PIN_COUNT, HAL_TRUE);
    fake_port_set_fault(HAL_GPIO_PIN_COUNT, HAL_TRUE);
    TEST_ASSERT_TRUE(fake_port_output(HAL_GPIO_PIN_COUNT) == HAL_FALSE);
    TEST_ASSERT_TRUE(fake_port_is_configured(HAL_GPIO_PIN_COUNT) == HAL_FALSE);
    TEST_ASSERT_TRUE(fake_port_pull(HAL_GPIO_PIN_COUNT) == HAL_PULL_NONE);

    fake_port_set_tick(42U);
    TEST_ASSERT_EQUAL_UINT32(42U, hal_tick_now_ms());
    hal_tick_init();
    TEST_ASSERT_EQUAL_UINT32(0U, hal_tick_now_ms());
}

static void test_tick_accumulates_microseconds_and_wraps(void)
{
    fake_port_set_tick_us(400U);
    TEST_ASSERT_EQUAL_UINT32(0U, hal_tick_now_ms());
    fake_port_set_tick_us(1250U);
    TEST_ASSERT_EQUAL_UINT32(1U, hal_tick_now_ms());
    fake_port_set_tick_us(2000U);
    TEST_ASSERT_EQUAL_UINT32(2U, hal_tick_now_ms());

    /* Advance past 2^32 us (~71.58 min) in two steps and wrap across 0xFFFFFFFFU. */
    hal_tick_init();
    fake_port_set_tick_us(0x80000000U);
    TEST_ASSERT_EQUAL_UINT32(2147483U, hal_tick_now_ms()); /* rest: 648 us */
    fake_port_set_tick_us(0xFFFFFC18U);
    TEST_ASSERT_EQUAL_UINT32(4294966U, hal_tick_now_ms()); /* rest: 296 us */
    fake_port_set_tick_us(704U);                           /* delta across wrap: 1704 us */
    TEST_ASSERT_EQUAL_UINT32(4294968U, hal_tick_now_ms()); /* rest: 0 us */
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_set_drives_active_level);
    RUN_TEST(test_get_inverts_active_low_input);
    RUN_TEST(test_all_pins_roundtrip);
    RUN_TEST(test_rejects_invalid_use);
    RUN_TEST(test_signal_rejects_faulty_pin);
    RUN_TEST(test_fake_port_bounds_and_tick_reset);
    RUN_TEST(test_tick_accumulates_microseconds_and_wraps);
    return UNITY_END();
}
