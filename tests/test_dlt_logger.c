#include "min_test.h"
#include "service/dlt_logger.h"

static const hal_u8 ecu_id[DLT_ID_LENGTH] = {(hal_u8)'P', (hal_u8)'I', (hal_u8)'C', (hal_u8)'O'};
static const hal_u8 app_id[DLT_ID_LENGTH] = {(hal_u8)'C', (hal_u8)'T', (hal_u8)'R', (hal_u8)'L'};
static const hal_u8 ctx_id[DLT_ID_LENGTH] = {(hal_u8)'P', (hal_u8)'I', (hal_u8)'D', (hal_u8)'1'};

static hal_u8 uart_buffer[DLT_MAX_FRAME_BYTES];
static hal_u8 uart_length = 0U;
static hal_u32 uart_calls = 0U;
static hal_status uart_status = HAL_OK;

static hal_u8 sram_buffer[DLT_MAX_FRAME_BYTES];
static hal_u8 sram_length = 0U;
static hal_u32 sram_calls = 0U;
static hal_status sram_status = HAL_OK;

static hal_u8 inet_buffer[DLT_MAX_FRAME_BYTES];
static hal_u8 inet_length = 0U;
static hal_u32 inet_calls = 0U;
static hal_status inet_status = HAL_OK;

static void copy_bytes(hal_u8 *destination, const hal_u8 *source, hal_u8 length)
{
    hal_u8 index;
    for (index = 0U; index < length; index++)
    {
        destination[index] = source[index];
    }
}

static hal_status uart_stream_write(const hal_u8 *octets, hal_u8 length)
{
    uart_calls++;
    if (uart_status == HAL_OK)
    {
        copy_bytes(uart_buffer, octets, length);
        uart_length = length;
    }
    return uart_status;
}

static hal_status sram_ringbuffer_write(const hal_u8 *octets, hal_u8 length)
{
    sram_calls++;
    if (sram_status == HAL_OK)
    {
        copy_bytes(sram_buffer, octets, length);
        sram_length = length;
    }
    return sram_status;
}

static hal_status inet_endpoint_write(const hal_u8 *octets, hal_u8 length)
{
    inet_calls++;
    if (inet_status == HAL_OK)
    {
        copy_bytes(inet_buffer, octets, length);
        inet_length = length;
    }
    return inet_status;
}

static const dlt_output_config multi_outputs[3] = {
    {DLT_INTERFACE_UART, DLT_SEVERITY_INFO, &uart_stream_write},
    {DLT_INTERFACE_RINGBUFFER, DLT_SEVERITY_ERROR, &sram_ringbuffer_write},
    {DLT_INTERFACE_INET, DLT_SEVERITY_VERBOSE, &inet_endpoint_write}};

static dlt_logger logger;

void setUp(void)
{
    uart_length = 0U;
    uart_calls = 0U;
    uart_status = HAL_OK;
    sram_length = 0U;
    sram_calls = 0U;
    sram_status = HAL_OK;
    inet_length = 0U;
    inet_calls = 0U;
    inet_status = HAL_OK;
    (void)dlt_logger_init(&logger, ecu_id, app_id, ctx_id, multi_outputs, 3U, HAL_NULL);
}

void tearDown(void)
{
}

static void test_dlt_logger_encodes_uart_and_sram_frames(void)
{
    static const hal_i32 arguments[2] = {0x11223344, -256};
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_logger_log(&logger, DLT_SEVERITY_ERROR, 150U, 0x01020304U, arguments, 2U));
    TEST_ASSERT_EQUAL_UINT32(1U, uart_calls);
    TEST_ASSERT_EQUAL_UINT32(1U, sram_calls);
    TEST_ASSERT_EQUAL_UINT32(1U, inet_calls);
    TEST_ASSERT_EQUAL_UINT8(38U, uart_length);
    TEST_ASSERT_EQUAL_UINT8(34U, sram_length);
    TEST_ASSERT_EQUAL_UINT8(34U, inet_length);
    TEST_ASSERT_EQUAL_UINT8((hal_u8)'D', uart_buffer[0]);
    TEST_ASSERT_EQUAL_UINT8((hal_u8)'L', uart_buffer[1]);
    TEST_ASSERT_EQUAL_UINT8((hal_u8)'S', uart_buffer[2]);
    TEST_ASSERT_EQUAL_UINT8(1U, uart_buffer[3]);
    TEST_ASSERT_EQUAL_UINT8(0x35U, uart_buffer[4]);
    TEST_ASSERT_EQUAL_UINT8(34U, uart_buffer[7]);
    TEST_ASSERT_EQUAL_UINT8(0x05U, uart_buffer[14]);
    TEST_ASSERT_EQUAL_UINT8(0xDCU, uart_buffer[15]);
    TEST_ASSERT_EQUAL_UINT8(0x35U, sram_buffer[0]);
    TEST_ASSERT_EQUAL_UINT8(0x20U, sram_buffer[12]);
    TEST_ASSERT_EQUAL_UINT8(2U, sram_buffer[13]);
    TEST_ASSERT_EQUAL_UINT8(0x04U, sram_buffer[22]);
    TEST_ASSERT_EQUAL_UINT8(0x44U, sram_buffer[26]);
    TEST_ASSERT_EQUAL_UINT8(0xFFU, inet_buffer[31]);
}

static void test_dlt_logger_filters_outputs_by_severity(void)
{
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_logger_log(&logger, DLT_SEVERITY_INFO, 200U, 10U, HAL_NULL, 0U));
    TEST_ASSERT_EQUAL_UINT32(1U, uart_calls);
    TEST_ASSERT_EQUAL_UINT32(0U, sram_calls);
    TEST_ASSERT_EQUAL_UINT32(1U, inet_calls);

    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_logger_log(&logger, DLT_SEVERITY_DEBUG, 250U, 11U, HAL_NULL, 0U));
    TEST_ASSERT_EQUAL_UINT32(1U, uart_calls);
    TEST_ASSERT_EQUAL_UINT32(0U, sram_calls);
    TEST_ASSERT_EQUAL_UINT32(2U, inet_calls);
}

static void test_dlt_logger_wraps_counter_and_packs_max_arguments(void)
{
    static const hal_i32 max_arguments[DLT_MAX_ARGUMENTS] = {
        HAL_I32_MIN, -1, 0, HAL_I32_MAX};
    logger.message_counter = 255U;
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK, dlt_logger_log(&logger, DLT_SEVERITY_FATAL, 0U, 0U, max_arguments, 0U));
    TEST_ASSERT_EQUAL_UINT8(255U, uart_buffer[5]);
    TEST_ASSERT_EQUAL_UINT8(30U, uart_length);
    TEST_ASSERT_EQUAL_UINT8(26U, sram_length);
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK,
        dlt_logger_log(
            &logger, DLT_SEVERITY_VERBOSE, 0xFFFFFFFFU, 0xFFFFFFFFU, max_arguments, DLT_MAX_ARGUMENTS));
    TEST_ASSERT_EQUAL_UINT8(0U, inet_buffer[1]);
    TEST_ASSERT_EQUAL_UINT8(42U, inet_length);
    TEST_ASSERT_EQUAL_UINT32(0U, dlt_logger_failures(&logger));
}

static void test_dlt_logger_counts_sink_write_failures(void)
{
    static const dlt_output_config max_outputs[DLT_MAX_OUTPUTS] = {
        {DLT_INTERFACE_UART, DLT_SEVERITY_FATAL, &uart_stream_write},
        {DLT_INTERFACE_RINGBUFFER, DLT_SEVERITY_WARN, &sram_ringbuffer_write},
        {DLT_INTERFACE_INET, DLT_SEVERITY_VERBOSE, &inet_endpoint_write},
        {DLT_INTERFACE_UART, DLT_SEVERITY_VERBOSE, &uart_stream_write}};
    TEST_ASSERT_EQUAL_STATUS(
        HAL_OK,
        dlt_logger_init(&logger, ecu_id, app_id, ctx_id, max_outputs, DLT_MAX_OUTPUTS, HAL_NULL));
    sram_status = HAL_ERR_FULL;
    inet_status = HAL_ERR_PIN;
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_PIN, dlt_logger_log(&logger, DLT_SEVERITY_FATAL, 10U, 1U, HAL_NULL, 0U));
    TEST_ASSERT_EQUAL_UINT32(2U, uart_calls);
    TEST_ASSERT_EQUAL_UINT32(1U, sram_calls);
    TEST_ASSERT_EQUAL_UINT32(1U, inet_calls);
    TEST_ASSERT_EQUAL_UINT32(2U, dlt_logger_failures(&logger));
}

static void test_dlt_logger_init_failures(void)
{
    static const dlt_output_config null_write[1] = {
        {DLT_INTERFACE_UART, DLT_SEVERITY_INFO, HAL_NULL}};
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG,
        dlt_logger_init(HAL_NULL, ecu_id, app_id, ctx_id, multi_outputs, 3U, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, dlt_logger_init(&logger, HAL_NULL, app_id, ctx_id, multi_outputs, 3U, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, dlt_logger_init(&logger, ecu_id, HAL_NULL, ctx_id, multi_outputs, 3U, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, dlt_logger_init(&logger, ecu_id, app_id, HAL_NULL, multi_outputs, 3U, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, dlt_logger_init(&logger, ecu_id, app_id, ctx_id, HAL_NULL, 3U, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, dlt_logger_init(&logger, ecu_id, app_id, ctx_id, multi_outputs, 0U, HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG,
        dlt_logger_init(
            &logger, ecu_id, app_id, ctx_id, multi_outputs, (hal_u8)(DLT_MAX_OUTPUTS + 1U), HAL_NULL));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, dlt_logger_init(&logger, ecu_id, app_id, ctx_id, null_write, 1U, HAL_NULL));
}

static void test_dlt_logger_log_failures(void)
{
    static const hal_i32 one_arg[1] = {42};
    dlt_logger unconfigured;

    unconfigured.configured = HAL_FALSE;
    unconfigured.write_failures = 99U;
    TEST_ASSERT_EQUAL_UINT32(0U, dlt_logger_failures(HAL_NULL));
    TEST_ASSERT_EQUAL_UINT32(0U, dlt_logger_failures(&unconfigured));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, dlt_logger_log(HAL_NULL, DLT_SEVERITY_INFO, 0U, 1U, HAL_NULL, 0U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, dlt_logger_log(&unconfigured, DLT_SEVERITY_INFO, 0U, 1U, HAL_NULL, 0U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG,
        dlt_logger_log(&logger, DLT_SEVERITY_INFO, 0U, 1U, one_arg, (hal_u8)(DLT_MAX_ARGUMENTS + 1U)));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, dlt_logger_log(&logger, DLT_SEVERITY_INFO, 0U, 1U, HAL_NULL, 1U));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_dlt_logger_encodes_uart_and_sram_frames);
    RUN_TEST(test_dlt_logger_filters_outputs_by_severity);
    RUN_TEST(test_dlt_logger_wraps_counter_and_packs_max_arguments);
    RUN_TEST(test_dlt_logger_counts_sink_write_failures);
    RUN_TEST(test_dlt_logger_init_failures);
    RUN_TEST(test_dlt_logger_log_failures);
    return UNITY_END();
}
