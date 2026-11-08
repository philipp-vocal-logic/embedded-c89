#include "app/app.h"
#include "min_test.h"
#include "port/fake_port.h"

#define LED_PIN 1U

static const hal_signal led = {LED_PIN, HAL_DIR_OUT, HAL_PULL_NONE, HAL_TRUE};

static const hal_u8 trace_ecu_id[DLT_ID_LENGTH] = {(hal_u8)'E', (hal_u8)'C', (hal_u8)'U', (hal_u8)'1'};
static const hal_u8 trace_app_id[DLT_ID_LENGTH] = {(hal_u8)'A', (hal_u8)'P', (hal_u8)'P', (hal_u8)'1'};
static const hal_u8 trace_ctx_id[DLT_ID_LENGTH] = {(hal_u8)'S', (hal_u8)'T', (hal_u8)'A', (hal_u8)'T'};
static const dlt_output_config trace_outputs[1] = {
    {DLT_INTERFACE_RINGBUFFER, DLT_SEVERITY_VERBOSE, &dlt_ringbuffer_write}};
static dlt_ringbuffer trace_ring;
static dlt_logger trace_logger;
static dlt_rpc trace_rpc;

void setUp(void)
{
    fake_port_reset();
    app_heartbeat_trace(HAL_NULL);
    app_heartbeat_control(HAL_NULL);
    (void)hal_signal_configure(&led);
    (void)dlt_ringbuffer_init(&trace_ring, 16U);
    (void)dlt_logger_init(
        &trace_logger, trace_ecu_id, trace_app_id, trace_ctx_id, trace_outputs, 1U);
    (void)dlt_rpc_init(&trace_rpc, &trace_logger);
}

void tearDown(void)
{
}

static hal_u32 decode_u32_le(const hal_u8 *buffer)
{
    return (hal_u32)buffer[0] | ((hal_u32)buffer[1] << 8U) | ((hal_u32)buffer[2] << 16U) |
           ((hal_u32)buffer[3] << 24U);
}

static void assert_dlt_packet(
    hal_u8 index, dlt_severity severity, hal_u32 message_id, hal_i32 first_argument)
{
    hal_u8 packet[DLT_RINGBUFFER_SLOT_BYTES];
    hal_u8 length = 0U;
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_read(&trace_ring, index, packet, &length));
    TEST_ASSERT_TRUE(length >= 30U);
    TEST_ASSERT_EQUAL_UINT8((hal_u8)((hal_u32)severity << 4U), packet[12]);
    TEST_ASSERT_EQUAL_UINT32(message_id, decode_u32_le(&packet[22]));
    TEST_ASSERT_EQUAL_INT32(first_argument, (hal_i32)decode_u32_le(&packet[26]));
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
    app_heartbeat_trace(&trace_logger);
    fake_port_set_tick(100U);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, app_heartbeat_init(&led));
    fake_port_set_tick(600U);
    app_heartbeat_run();
    fake_port_set_tick(1100U);
    app_heartbeat_run();
    fake_port_set_fault(LED_PIN, HAL_TRUE);
    fake_port_set_tick(1600U);
    app_heartbeat_run();

    TEST_ASSERT_EQUAL_UINT8(4U, dlt_ringbuffer_count(&trace_ring));
    assert_dlt_packet(0U, DLT_SEVERITY_INFO, APP_TRACE_HEARTBEAT_INIT, 0);
    assert_dlt_packet(1U, DLT_SEVERITY_INFO, APP_TRACE_HEARTBEAT_STATE, 1);
    assert_dlt_packet(2U, DLT_SEVERITY_INFO, APP_TRACE_HEARTBEAT_STATE, 0);
    assert_dlt_packet(3U, DLT_SEVERITY_ERROR, APP_TRACE_HEARTBEAT_FAULT, 1);
}

static void test_heartbeat_manual_mode_waits_for_scheduled_flag(void)
{
    static const hal_i32 manual_mode[1] = {1};
    static const hal_i32 flag_high[2] = {(hal_i32)APP_RPC_FLAG_HEARTBEAT, 1};
    static const hal_i32 flag_low[2] = {(hal_i32)APP_RPC_FLAG_HEARTBEAT, 0};

    app_heartbeat_trace(&trace_logger);
    app_heartbeat_control(&trace_rpc);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, app_heartbeat_init(&led));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_rpc_request(&trace_rpc, 10U, DLT_RPC_SERVICE_SWITCH_MODE, manual_mode, 1U));

    /* Without a pending flag, scheduled runs hold the current LED state. */
    app_heartbeat_run();
    TEST_ASSERT_TRUE(fake_port_output(LED_PIN) == HAL_FALSE);

    /* Setting the flag does not change the LED until the scheduled task runs. */
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_rpc_request(&trace_rpc, 20U, DLT_RPC_SERVICE_SET_FLAG, flag_high, 2U));
    TEST_ASSERT_TRUE(fake_port_output(LED_PIN) == HAL_FALSE);
    app_heartbeat_run();
    TEST_ASSERT_TRUE(fake_port_output(LED_PIN) == HAL_TRUE);

    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_rpc_request(&trace_rpc, 30U, DLT_RPC_SERVICE_SET_FLAG, flag_low, 2U));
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
