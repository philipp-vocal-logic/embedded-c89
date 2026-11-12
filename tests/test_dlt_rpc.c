#include "min_test.h"
#include "service/dlt_rpc.h"

static const hal_u8 ecu_id[DLT_ID_LENGTH] = {(hal_u8)'E', (hal_u8)'C', (hal_u8)'U', (hal_u8)'1'};
static const hal_u8 app_id[DLT_ID_LENGTH] = {(hal_u8)'A', (hal_u8)'P', (hal_u8)'P', (hal_u8)'1'};
static const hal_u8 ctx_id[DLT_ID_LENGTH] = {(hal_u8)'S', (hal_u8)'T', (hal_u8)'A', (hal_u8)'T'};
static dlt_ringbuffer trace_ring;
static const dlt_output_config trace_outputs[1] = {
    {DLT_INTERFACE_RINGBUFFER, DLT_SEVERITY_VERBOSE, HAL_NULL}};
static dlt_logger logger;
static dlt_rpc rpc;

void setUp(void)
{
    (void)dlt_ringbuffer_init(&trace_ring, 16U);
    (void)dlt_logger_init(&logger, ecu_id, app_id, ctx_id, trace_outputs, 1U, &trace_ring);
    (void)dlt_rpc_init(&rpc, &logger);
}

void tearDown(void)
{
}

static hal_u32 decode_u32_le(const hal_u8 *buffer)
{
    return (hal_u32)buffer[0] | ((hal_u32)buffer[1] << 8U) | ((hal_u32)buffer[2] << 16U) |
           ((hal_u32)buffer[3] << 24U);
}

static void assert_rpc_response(
    hal_u8 index, dlt_severity severity, hal_status response_status, hal_i32 expected_detail)
{
    hal_u8 packet[DLT_RINGBUFFER_SLOT_BYTES];
    hal_u8 length = 0U;
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_read(&trace_ring, index, packet, &length));
    TEST_ASSERT_EQUAL_UINT8(34U, length);
    TEST_ASSERT_EQUAL_UINT8((hal_u8)((hal_u32)severity << 4U), packet[12]);
    TEST_ASSERT_EQUAL_UINT32(DLT_RPC_RESPONSE_ID, decode_u32_le(&packet[22]));
    TEST_ASSERT_EQUAL_INT32((hal_i32)response_status, (hal_i32)decode_u32_le(&packet[26]));
    TEST_ASSERT_EQUAL_INT32(expected_detail, (hal_i32)decode_u32_le(&packet[30]));
}

static void test_dlt_rpc_mode_and_deferred_flags(void)
{
    static const hal_i32 manual_mode[1] = {1};
    static const hal_i32 normal_mode[1] = {0};
    static const hal_i32 flag_zero_high[2] = {0, 1};
    static const hal_i32 flag_one_low[2] = {1, 99};
    hal_i32 parameter = 0;

    TEST_ASSERT_TRUE(dlt_rpc_mode(&rpc) == DLT_MODE_NORMAL);
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_rpc_request(&rpc, 10U, DLT_RPC_SERVICE_SWITCH_MODE, manual_mode, 1U));
    TEST_ASSERT_TRUE(dlt_rpc_mode(&rpc) == DLT_MODE_MANUAL);
    assert_rpc_response(0U, DLT_SEVERITY_INFO, HAL_OK, 1);

    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_rpc_request(&rpc, 20U, DLT_RPC_SERVICE_SET_FLAG, flag_zero_high, 2U));
    assert_rpc_response(1U, DLT_SEVERITY_INFO, HAL_OK, 0);
    TEST_ASSERT_TRUE(dlt_rpc_take_flag(&rpc, 0U, &parameter) == HAL_TRUE);
    TEST_ASSERT_EQUAL_INT32(1, parameter);
    TEST_ASSERT_TRUE(dlt_rpc_take_flag(&rpc, 0U, &parameter) == HAL_FALSE);

    /* Switching back to normal mode clears any unconsumed flags. */
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_rpc_request(&rpc, 30U, DLT_RPC_SERVICE_SET_FLAG, flag_one_low, 2U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_rpc_request(&rpc, 40U, DLT_RPC_SERVICE_SWITCH_MODE, normal_mode, 1U));
    TEST_ASSERT_TRUE(dlt_rpc_mode(&rpc) == DLT_MODE_NORMAL);
    TEST_ASSERT_TRUE(dlt_rpc_take_flag(&rpc, 1U, &parameter) == HAL_FALSE);
}

static void test_dlt_rpc_inbox_polling(void)
{
    static const hal_i32 manual_mode[1] = {1};
    static const hal_i32 set_flag_two[2] = {2, -42};
    dlt_ringbuffer inbox;
    dlt_logger encoder;
    hal_i32 parameter = 0;

    /* Encode two RPC request packets into inbox without disturbing trace_ring. */
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_init(&inbox, 4U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_logger_init(&encoder, ecu_id, app_id, ctx_id, trace_outputs, 1U, &inbox));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_logger_log(&encoder, DLT_SEVERITY_INFO, 5U, DLT_RPC_SERVICE_SWITCH_MODE, manual_mode, 1U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_logger_log(&encoder, DLT_SEVERITY_INFO, 6U, DLT_RPC_SERVICE_SET_FLAG, set_flag_two, 2U));

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_rpc_poll(&rpc, &inbox, 100U));
    TEST_ASSERT_EQUAL_UINT8(0U, dlt_ringbuffer_count(&inbox));
    TEST_ASSERT_TRUE(dlt_rpc_mode(&rpc) == DLT_MODE_MANUAL);
    TEST_ASSERT_TRUE(dlt_rpc_take_flag(&rpc, 2U, &parameter) == HAL_TRUE);
    TEST_ASSERT_EQUAL_INT32(-42, parameter);
    TEST_ASSERT_EQUAL_UINT8(2U, dlt_ringbuffer_count(&trace_ring));
}

static void test_dlt_rpc_request_failures(void)
{
    static const hal_i32 bad_mode[1] = {2};
    static const hal_i32 bad_flag[2] = {9, 1};
    static const hal_i32 valid_flag[2] = {0, 1};
    dlt_logger unconfigured_logger;
    dlt_rpc unconfigured_rpc;

    unconfigured_logger.configured = HAL_FALSE;
    unconfigured_rpc.configured = HAL_FALSE;
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_rpc_init(HAL_NULL, &logger));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_rpc_init(&unconfigured_rpc, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_rpc_init(&unconfigured_rpc, &unconfigured_logger));
    TEST_ASSERT_TRUE(dlt_rpc_mode(HAL_NULL) == DLT_MODE_NORMAL);
    TEST_ASSERT_TRUE(dlt_rpc_mode(&unconfigured_rpc) == DLT_MODE_NORMAL);

    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_rpc_request(HAL_NULL, 0U, 1U, HAL_NULL, 0U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_rpc_request(&unconfigured_rpc, 0U, 1U, HAL_NULL, 0U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, dlt_rpc_request(&rpc, 0U, 1U, bad_mode, (hal_u8)(DLT_MAX_ARGUMENTS + 1U)));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_rpc_request(&rpc, 0U, 1U, HAL_NULL, 1U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_rpc_request(&rpc, 0U, 0x9999U, HAL_NULL, 0U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, dlt_rpc_request(&rpc, 0U, DLT_RPC_SERVICE_SWITCH_MODE, HAL_NULL, 0U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, dlt_rpc_request(&rpc, 0U, DLT_RPC_SERVICE_SWITCH_MODE, bad_mode, 1U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, dlt_rpc_request(&rpc, 0U, DLT_RPC_SERVICE_SET_FLAG, bad_mode, 1U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, dlt_rpc_request(&rpc, 0U, DLT_RPC_SERVICE_SET_FLAG, bad_flag, 2U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_RANGE, dlt_rpc_request(&rpc, 0U, DLT_RPC_SERVICE_SET_FLAG, valid_flag, 2U));
}

static void test_dlt_rpc_flag_and_poll_failures(void)
{
    dlt_ringbuffer inbox;
    dlt_rpc unconfigured_rpc;
    hal_u8 malformed[26];
    hal_i32 parameter = 0;

    unconfigured_rpc.configured = HAL_FALSE;
    TEST_ASSERT_TRUE(dlt_rpc_take_flag(HAL_NULL, 0U, &parameter) == HAL_FALSE);
    TEST_ASSERT_TRUE(dlt_rpc_take_flag(&unconfigured_rpc, 0U, &parameter) == HAL_FALSE);
    TEST_ASSERT_TRUE(dlt_rpc_take_flag(&rpc, 0U, &parameter) == HAL_FALSE);
    rpc.mode = DLT_MODE_MANUAL;
    TEST_ASSERT_TRUE(dlt_rpc_take_flag(&rpc, DLT_RPC_MAX_FLAGS, &parameter) == HAL_FALSE);
    TEST_ASSERT_TRUE(dlt_rpc_take_flag(&rpc, 0U, HAL_NULL) == HAL_FALSE);
    TEST_ASSERT_TRUE(dlt_rpc_take_flag(&rpc, 0U, &parameter) == HAL_FALSE);

    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_init(&inbox, 8U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_rpc_poll(HAL_NULL, &inbox, 0U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_rpc_poll(&unconfigured_rpc, &inbox, 0U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_rpc_poll(&rpc, HAL_NULL, 0U));

    for (parameter = 0; parameter < 26; parameter++)
    {
        malformed[parameter] = 0U;
    }
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_push(&inbox, malformed, 20U));
    malformed[DLT_ARGC_OFFSET] = (hal_u8)(DLT_MAX_ARGUMENTS + 1U);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_push(&inbox, malformed, 26U));
    malformed[DLT_ARGC_OFFSET] = 1U;
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_push(&inbox, malformed, 26U));
    malformed[DLT_ARGC_OFFSET] = 0U;
    malformed[3] = 26U;
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_push(&inbox, malformed, 26U));
    malformed[0] = DLT_HTYP_STANDARD;
    malformed[2] = 1U;
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_push(&inbox, malformed, 26U));
    malformed[2] = 0U;
    malformed[3] = 0U;
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_ringbuffer_push(&inbox, malformed, 26U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, dlt_rpc_poll(&rpc, &inbox, 0U));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_dlt_rpc_mode_and_deferred_flags);
    RUN_TEST(test_dlt_rpc_inbox_polling);
    RUN_TEST(test_dlt_rpc_request_failures);
    RUN_TEST(test_dlt_rpc_flag_and_poll_failures);
    return UNITY_END();
}
