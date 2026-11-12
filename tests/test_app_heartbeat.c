#include "app/app.h"
#include "app/app_control.h"
#include "app/app_log.h"
#include "dlt_test_support.h"
#include "min_test.h"
#include "port/fake_port.h"

#define LED_PIN 1U

static const hal_signal led = {LED_PIN, HAL_DIR_OUT, HAL_PULL_NONE, HAL_TRUE};
static dlt_test_fixture fixture;

void setUp(void)
{
    fake_port_reset();
    dlt_test_reset(&fixture);
    (void)hal_signal_configure(&led);
}

void tearDown(void)
{
}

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

static void test_heartbeat_counts_write_faults_and_recovers(void)
{
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, app_heartbeat_init(&led));
    fake_port_set_fault(LED_PIN, HAL_TRUE);
    app_heartbeat_run();
    TEST_ASSERT_EQUAL_UINT32(1U, app_heartbeat_errors());
    fake_port_set_fault(LED_PIN, HAL_FALSE);
    app_heartbeat_run(); /* recovers and toggles from the last good state */
    TEST_ASSERT_TRUE(fake_port_output(LED_PIN) == HAL_TRUE);
    TEST_ASSERT_EQUAL_UINT32(1U, app_heartbeat_errors());
}

static void test_heartbeat_rejects_invalid_or_faulty_init(void)
{
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, app_heartbeat_init(HAL_NULL));
    app_heartbeat_run();
    TEST_ASSERT_EQUAL_UINT32(1U, app_heartbeat_errors());
    fake_port_set_fault(LED_PIN, HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_PIN, app_heartbeat_init(&led));
}

static void test_heartbeat_traces_state_and_faults_to_sram_ringbuffer(void)
{
    dlt_test_bind_logger(&fixture);
    fake_port_set_tick(100U);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, app_heartbeat_init(&led));
    fake_port_set_tick(600U);
    app_heartbeat_run();
    fake_port_set_tick(1100U);
    app_heartbeat_run();
    fake_port_set_fault(LED_PIN, HAL_TRUE);
    fake_port_set_tick(1600U);
    app_heartbeat_run();

#if APP_LOG_LEVEL >= APP_LOG_LEVEL_INFO
    TEST_ASSERT_EQUAL_UINT8(4U, dlt_ringbuffer_count(&fixture.ring));
    DLT_TEST_ASSERT_PACKET_0(&fixture, 0U, DLT_SEVERITY_INFO, APP_TRACE_HEARTBEAT_INIT);
    DLT_TEST_ASSERT_PACKET_1(&fixture, 1U, DLT_SEVERITY_INFO, APP_TRACE_HEARTBEAT_STATE, 1);
    DLT_TEST_ASSERT_PACKET_1(&fixture, 2U, DLT_SEVERITY_INFO, APP_TRACE_HEARTBEAT_STATE, 0);
    DLT_TEST_ASSERT_PACKET_1(&fixture, 3U, DLT_SEVERITY_ERROR, APP_TRACE_HEARTBEAT_FAULT, 1);
#elif APP_LOG_LEVEL >= APP_LOG_LEVEL_ERROR
    TEST_ASSERT_EQUAL_UINT8(1U, dlt_ringbuffer_count(&fixture.ring));
    DLT_TEST_ASSERT_PACKET_1(&fixture, 0U, DLT_SEVERITY_ERROR, APP_TRACE_HEARTBEAT_FAULT, 1);
#else
    TEST_ASSERT_EQUAL_UINT8(0U, dlt_ringbuffer_count(&fixture.ring));
#endif
}

static void test_heartbeat_manual_mode_waits_for_scheduled_flag(void)
{
    static const hal_i32 manual_mode[1] = {1};
    static const hal_i32 flag_high[2] = {(hal_i32)APP_RPC_FLAG_HEARTBEAT, 1};
    static const hal_i32 flag_low[2] = {(hal_i32)APP_RPC_FLAG_HEARTBEAT, 0};

    dlt_test_bind(&fixture);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, app_heartbeat_init(&led));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_rpc_request(&fixture.rpc, 10U, DLT_RPC_SERVICE_SWITCH_MODE, manual_mode, 1U));

    /* Without a pending flag, scheduled runs hold the current LED state. */
    app_heartbeat_run();
    TEST_ASSERT_TRUE(fake_port_output(LED_PIN) == HAL_FALSE);

    /* Setting the flag does not change the LED until the scheduled task runs. */
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_rpc_request(&fixture.rpc, 20U, DLT_RPC_SERVICE_SET_FLAG, flag_high, 2U));
    TEST_ASSERT_TRUE(fake_port_output(LED_PIN) == HAL_FALSE);
    app_heartbeat_run();
    TEST_ASSERT_TRUE(fake_port_output(LED_PIN) == HAL_TRUE);

    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_rpc_request(&fixture.rpc, 30U, DLT_RPC_SERVICE_SET_FLAG, flag_low, 2U));
    app_heartbeat_run();
    TEST_ASSERT_TRUE(fake_port_output(LED_PIN) == HAL_FALSE);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_heartbeat_toggles_each_run);
    RUN_TEST(test_heartbeat_counts_write_faults_and_recovers);
    RUN_TEST(test_heartbeat_rejects_invalid_or_faulty_init);
    RUN_TEST(test_heartbeat_traces_state_and_faults_to_sram_ringbuffer);
    RUN_TEST(test_heartbeat_manual_mode_waits_for_scheduled_flag);
    return UNITY_END();
}
