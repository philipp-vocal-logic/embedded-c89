#include "app/app.h"
#include "app/app_control.h"
#include "app/app_log.h"
#include "dlt_test_support.h"
#include "min_test.h"
#include "port/fake_port.h"

#define BUTTON_PIN 2U
#define USER_PIN 3U

static const hal_signal button = {BUTTON_PIN, HAL_DIR_IN, HAL_PULL_UP, HAL_FALSE};
static const hal_signal user_led = {USER_PIN, HAL_DIR_OUT, HAL_PULL_NONE, HAL_TRUE};
static dlt_test_fixture fixture;

void setUp(void)
{
    fake_port_reset();
    dlt_test_reset(&fixture);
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

static void test_button_press_after_stable_samples(void)
{
    hal_bool pressed = HAL_TRUE;
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, app_button_init(&button, &user_led));
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, app_button_state(&pressed));
    TEST_ASSERT_TRUE(pressed == HAL_FALSE);
    sample_button(HAL_TRUE, (hal_u8)(APP_DEBOUNCE_SAMPLES + 1U));
    TEST_ASSERT_TRUE(fake_port_output(USER_PIN) == HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, app_button_state(&pressed));
    TEST_ASSERT_TRUE(pressed == HAL_TRUE);
    sample_button(HAL_FALSE, (hal_u8)(APP_DEBOUNCE_SAMPLES + 1U));
    TEST_ASSERT_TRUE(fake_port_output(USER_PIN) == HAL_FALSE);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, app_button_state(&pressed));
    TEST_ASSERT_TRUE(pressed == HAL_FALSE);
    TEST_ASSERT_EQUAL_UINT32(0U, app_button_errors());
}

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

static void test_button_read_fault_keeps_led(void)
{
    hal_bool pressed = HAL_TRUE;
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
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, app_button_state(&pressed));
    TEST_ASSERT_TRUE(pressed == HAL_FALSE);
    fake_port_set_fault(USER_PIN, HAL_FALSE);
    sample_button(HAL_FALSE, 1U);
    TEST_ASSERT_TRUE(fake_port_output(USER_PIN) == HAL_FALSE);
}

static void test_button_rejects_missing_signals(void)
{
    hal_bool pressed = HAL_FALSE;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, app_button_init(HAL_NULL, &user_led));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, app_button_init(&user_led, &user_led));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, app_button_init(&button, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, app_button_init(&button, &button));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, app_button_state(HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, app_button_state(&pressed));
    app_button_run();
    TEST_ASSERT_EQUAL_UINT32(1U, app_button_errors());
}

static void test_button_traces_debounced_state_and_faults_to_sram_ringbuffer(void)
{
    dlt_test_bind_logger(&fixture);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, app_button_init(&button, &user_led));
    sample_button(HAL_TRUE, (hal_u8)(APP_DEBOUNCE_SAMPLES - 1U));
    sample_button(HAL_TRUE, 1U);

    fake_port_set_fault(BUTTON_PIN, HAL_TRUE);
    app_button_run();
    fake_port_set_fault(BUTTON_PIN, HAL_FALSE);
    fake_port_set_fault(USER_PIN, HAL_TRUE);
    sample_button(HAL_FALSE, APP_DEBOUNCE_SAMPLES);

#if APP_LOG_LEVEL >= APP_LOG_LEVEL_INFO
    TEST_ASSERT_EQUAL_UINT8(4U, dlt_ringbuffer_count(&fixture.ring));
    DLT_TEST_ASSERT_PACKET_0(&fixture, 0U, DLT_SEVERITY_INFO, APP_TRACE_BUTTON_INIT);
    DLT_TEST_ASSERT_PACKET_1(&fixture, 1U, DLT_SEVERITY_INFO, APP_TRACE_BUTTON_STATE, 1);
    DLT_TEST_ASSERT_PACKET_1(&fixture, 2U, DLT_SEVERITY_ERROR, APP_TRACE_BUTTON_FAULT, 1);
    DLT_TEST_ASSERT_PACKET_1(&fixture, 3U, DLT_SEVERITY_ERROR, APP_TRACE_BUTTON_FAULT, 2);
#elif APP_LOG_LEVEL >= APP_LOG_LEVEL_ERROR
    TEST_ASSERT_EQUAL_UINT8(2U, dlt_ringbuffer_count(&fixture.ring));
    DLT_TEST_ASSERT_PACKET_1(&fixture, 0U, DLT_SEVERITY_ERROR, APP_TRACE_BUTTON_FAULT, 1);
    DLT_TEST_ASSERT_PACKET_1(&fixture, 1U, DLT_SEVERITY_ERROR, APP_TRACE_BUTTON_FAULT, 2);
#else
    TEST_ASSERT_EQUAL_UINT8(0U, dlt_ringbuffer_count(&fixture.ring));
#endif
}

static void test_button_manual_mode_applies_flag_on_scheduled_ticks(void)
{
    static const hal_i32 manual_mode[1] = {1};
    static const hal_i32 flag_press[2] = {(hal_i32)APP_RPC_FLAG_BUTTON, 1};
    static const hal_i32 flag_release[2] = {(hal_i32)APP_RPC_FLAG_BUTTON, 0};

    dlt_test_bind(&fixture);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, app_button_init(&button, &user_led));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_rpc_request(&fixture.rpc, 10U, DLT_RPC_SERVICE_SWITCH_MODE, manual_mode, 1U));

    /* Physical button presses are ignored while manual control mode is active. */
    sample_button(HAL_TRUE, APP_DEBOUNCE_SAMPLES);
    TEST_ASSERT_TRUE(fake_port_output(USER_PIN) == HAL_FALSE);

    /* Setting the RPC flag only takes effect as scheduled ticks advance. */
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_rpc_request(&fixture.rpc, 20U, DLT_RPC_SERVICE_SET_FLAG, flag_press, 2U));
    TEST_ASSERT_TRUE(fake_port_output(USER_PIN) == HAL_FALSE);
    sample_button(HAL_FALSE, APP_DEBOUNCE_SAMPLES);
    TEST_ASSERT_TRUE(fake_port_output(USER_PIN) == HAL_TRUE);

    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_rpc_request(&fixture.rpc, 30U, DLT_RPC_SERVICE_SET_FLAG, flag_release, 2U));
    sample_button(HAL_FALSE, APP_DEBOUNCE_SAMPLES);
    TEST_ASSERT_TRUE(fake_port_output(USER_PIN) == HAL_FALSE);
}

static void test_button_manual_mode_exit_clears_latched_press(void)
{
    static const hal_i32 normal_mode[1] = {0};
    static const hal_i32 manual_mode[1] = {1};
    static const hal_i32 flag_press[2] = {(hal_i32)APP_RPC_FLAG_BUTTON, 1};

    dlt_test_bind(&fixture);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, app_button_init(&button, &user_led));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_rpc_request(&fixture.rpc, 10U, DLT_RPC_SERVICE_SWITCH_MODE, manual_mode, 1U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_rpc_request(&fixture.rpc, 20U, DLT_RPC_SERVICE_SET_FLAG, flag_press, 2U));
    sample_button(HAL_FALSE, APP_DEBOUNCE_SAMPLES);
    TEST_ASSERT_TRUE(fake_port_output(USER_PIN) == HAL_TRUE);

    /* Returning to normal mode releases via physical input and clears manual latch. */
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_rpc_request(&fixture.rpc, 30U, DLT_RPC_SERVICE_SWITCH_MODE, normal_mode, 1U));
    sample_button(HAL_FALSE, APP_DEBOUNCE_SAMPLES);
    TEST_ASSERT_TRUE(fake_port_output(USER_PIN) == HAL_FALSE);

    /* Re-entering manual mode without a new flag must not replay the stale press. */
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_rpc_request(&fixture.rpc, 40U, DLT_RPC_SERVICE_SWITCH_MODE, manual_mode, 1U));
    sample_button(HAL_FALSE, APP_DEBOUNCE_SAMPLES);
    TEST_ASSERT_TRUE(fake_port_output(USER_PIN) == HAL_FALSE);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_button_press_after_stable_samples);
    RUN_TEST(test_button_ignores_short_bounce);
    RUN_TEST(test_button_read_fault_keeps_led);
    RUN_TEST(test_button_rejects_missing_signals);
    RUN_TEST(test_button_traces_debounced_state_and_faults_to_sram_ringbuffer);
    RUN_TEST(test_button_manual_mode_applies_flag_on_scheduled_ticks);
    RUN_TEST(test_button_manual_mode_exit_clears_latched_press);
    return UNITY_END();
}
