#include "app/app.h"
#include "min_test.h"
#include "port/fake_port.h"

#define LED_PIN 1U
#define BUTTON_PIN 2U
#define USER_PIN 3U

static const hal_signal led = {LED_PIN, HAL_DIR_OUT, HAL_PULL_NONE, HAL_TRUE};
static const hal_signal button = {BUTTON_PIN, HAL_DIR_IN, HAL_PULL_UP, HAL_FALSE};
static const hal_signal user_led = {USER_PIN, HAL_DIR_OUT, HAL_PULL_NONE, HAL_TRUE};

void setUp(void)
{
    fake_port_reset();
    (void)hal_signal_configure(&led);
    (void)hal_signal_configure(&button);
    (void)hal_signal_configure(&user_led);
    fake_port_set_input(BUTTON_PIN, HAL_TRUE); /* released (active low) */
}

void tearDown(void)
{
}

static void sample_button(hal_bool pressed, hal_u8 count)
{
    hal_u8 index;
    fake_port_set_input(BUTTON_PIN, (pressed == HAL_TRUE) ? HAL_FALSE : HAL_TRUE);
    for (index = 0U; index < count; index++)
    {
        app_button_run();
    }
}

/* @trace("REQ-HEARTBEAT") */
static void test_heartbeat_toggles_each_run(void)
{
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, app_heartbeat_init(&led));
    TEST_ASSERT_TRUE(fake_port_output(LED_PIN) == HAL_FALSE);
    app_heartbeat_run();
    TEST_ASSERT_TRUE(fake_port_output(LED_PIN) == HAL_TRUE);
    app_heartbeat_run();
    TEST_ASSERT_TRUE(fake_port_output(LED_PIN) == HAL_FALSE);
    TEST_ASSERT_EQUAL_UINT32(0U, app_heartbeat_errors());
}

/* @trace("REQ-HEARTBEAT") */
static void test_heartbeat_counts_write_faults(void)
{
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, app_heartbeat_init(&led));
    fake_port_set_fault(LED_PIN, HAL_TRUE);
    app_heartbeat_run();
    TEST_ASSERT_EQUAL_UINT32(1U, app_heartbeat_errors());
    fake_port_set_fault(LED_PIN, HAL_FALSE);
    app_heartbeat_run(); /* recovers and toggles from the last good state */
    TEST_ASSERT_TRUE(fake_port_output(LED_PIN) == HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, app_heartbeat_init(HAL_NULL));
    app_heartbeat_run();
    TEST_ASSERT_EQUAL_UINT32(1U, app_heartbeat_errors());
    fake_port_set_fault(LED_PIN, HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_PIN, app_heartbeat_init(&led));
}

/* @trace("REQ-DEBOUNCE") */
static void test_button_press_after_stable_samples(void)
{
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, app_button_init(&button, &user_led));
    sample_button(HAL_TRUE, (hal_u8)(APP_DEBOUNCE_SAMPLES + 1U));
    TEST_ASSERT_TRUE(fake_port_output(USER_PIN) == HAL_TRUE);
    sample_button(HAL_FALSE, (hal_u8)(APP_DEBOUNCE_SAMPLES + 1U));
    TEST_ASSERT_TRUE(fake_port_output(USER_PIN) == HAL_FALSE);
    TEST_ASSERT_EQUAL_UINT32(0U, app_button_errors());
}

/* @trace("REQ-DEBOUNCE") */
static void test_button_ignores_short_bounce(void)
{
    hal_u8 bounce;
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, app_button_init(&button, &user_led));
    sample_button(HAL_TRUE, (hal_u8)(APP_DEBOUNCE_SAMPLES - 1U));
    TEST_ASSERT_TRUE(fake_port_output(USER_PIN) == HAL_FALSE);
    for (bounce = 0U; bounce < 10U; bounce++)
    {
        sample_button((hal_bool)(bounce & 1U), 1U);
    }
    TEST_ASSERT_TRUE(fake_port_output(USER_PIN) == HAL_FALSE);
    sample_button(HAL_TRUE, 1U); /* completes N samples after the last bounce */
    sample_button(HAL_TRUE, 1U);
    TEST_ASSERT_TRUE(fake_port_output(USER_PIN) == HAL_TRUE);
}

/* @trace("REQ-DEBOUNCE") */
static void test_button_read_fault_keeps_led(void)
{
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, app_button_init(&button, &user_led));
    sample_button(HAL_TRUE, (hal_u8)(APP_DEBOUNCE_SAMPLES - 1U));
    fake_port_set_fault(BUTTON_PIN, HAL_TRUE);
    app_button_run();
    TEST_ASSERT_EQUAL_UINT32(1U, app_button_errors());
    fake_port_set_fault(BUTTON_PIN, HAL_FALSE);
    sample_button(HAL_TRUE, 1U); /* debounce restarted after the fault */
    TEST_ASSERT_TRUE(fake_port_output(USER_PIN) == HAL_FALSE);
    sample_button(HAL_TRUE, (hal_u8)(APP_DEBOUNCE_SAMPLES - 1U));
    TEST_ASSERT_TRUE(fake_port_output(USER_PIN) == HAL_TRUE);
    fake_port_set_fault(USER_PIN, HAL_TRUE);
    sample_button(HAL_FALSE, APP_DEBOUNCE_SAMPLES);
    TEST_ASSERT_EQUAL_UINT32(2U, app_button_errors());
}

/* @trace("REQ-DEBOUNCE") */
static void test_button_rejects_missing_signals(void)
{
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, app_button_init(HAL_NULL, &user_led));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, app_button_init(&button, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, app_button_init(&button, &button)); /* LED must be output */
    app_button_run();
    TEST_ASSERT_EQUAL_UINT32(1U, app_button_errors());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_heartbeat_toggles_each_run);
    RUN_TEST(test_heartbeat_counts_write_faults);
    RUN_TEST(test_button_press_after_stable_samples);
    RUN_TEST(test_button_ignores_short_bounce);
    RUN_TEST(test_button_read_fault_keeps_led);
    RUN_TEST(test_button_rejects_missing_signals);
    return UNITY_END();
}
