#include "dlt_test_support.h"
#include "app/app_control.h"
#include "app/app_log.h"

static const hal_u8 trace_ecu_id[DLT_ID_LENGTH] = {
    (hal_u8)'E', (hal_u8)'C', (hal_u8)'U', (hal_u8)'1'};
static const hal_u8 trace_app_id[DLT_ID_LENGTH] = {
    (hal_u8)'A', (hal_u8)'P', (hal_u8)'P', (hal_u8)'1'};
static const hal_u8 trace_ctx_id[DLT_ID_LENGTH] = {
    (hal_u8)'S', (hal_u8)'T', (hal_u8)'A', (hal_u8)'T'};
static const dlt_output_config trace_outputs[1] = {
    {DLT_INTERFACE_RINGBUFFER, DLT_SEVERITY_VERBOSE, HAL_NULL}};

static hal_u32 decode_u32_le(const hal_u8 *buffer)
{
    return (hal_u32)buffer[0] | ((hal_u32)buffer[1] << 8U) | ((hal_u32)buffer[2] << 16U) |
           ((hal_u32)buffer[3] << 24U);
}

static hal_u32 decode_u32_be(const hal_u8 *buffer)
{
    return ((hal_u32)buffer[0] << 24U) | ((hal_u32)buffer[1] << 16U) |
           ((hal_u32)buffer[2] << 8U) | (hal_u32)buffer[3];
}

void dlt_test_reset(dlt_test_fixture *fixture)
{
    APP_LOG_BIND(HAL_NULL);
    app_control_bind(HAL_NULL);
    (void)dlt_ringbuffer_init(&fixture->ring, 16U);
    (void)dlt_logger_init(
        &fixture->logger,
        trace_ecu_id,
        trace_app_id,
        trace_ctx_id,
        trace_outputs,
        1U,
        &fixture->ring);
    (void)dlt_rpc_init(&fixture->rpc, &fixture->logger);
}

void dlt_test_bind(dlt_test_fixture *fixture)
{
    APP_LOG_BIND(&fixture->logger);
    app_control_bind(&fixture->rpc);
}

void dlt_test_bind_logger(dlt_test_fixture *fixture)
{
#if APP_LOG_LEVEL == APP_LOG_LEVEL_OFF
    (void)fixture;
#endif
    APP_LOG_BIND(&fixture->logger);
}

hal_status dlt_test_read_packet(
    const dlt_test_fixture *fixture, hal_u8 index, dlt_test_packet *packet_out)
{
    hal_u8 packet[DLT_RINGBUFFER_SLOT_BYTES];
    hal_u8 length = 0U;
    hal_status status = HAL_ERR_ARG;
    if ((fixture != HAL_NULL) && (packet_out != HAL_NULL) &&
        (dlt_ringbuffer_read(&fixture->ring, index, packet, &length) == HAL_OK) &&
        (length >= DLT_PAYLOAD_OFFSET))
    {
        hal_u8 argument_count = packet[DLT_ARGC_OFFSET];
        hal_u8 expected_length = (hal_u8)(DLT_PAYLOAD_OFFSET + (4U * argument_count));
        if ((packet[0] == DLT_HTYP_STANDARD) && (argument_count <= DLT_MAX_ARGUMENTS) &&
            (length == expected_length) && ((packet[12] & 0x0FU) == 0U))
        {
            hal_u8 argument_index;
            packet_out->severity = (hal_u8)(packet[12] >> 4U);
            packet_out->argument_count = argument_count;
            packet_out->timestamp_ms = decode_u32_be(&packet[8]) / HAL_DLT_TICKS_PER_MS;
            packet_out->message_id = decode_u32_le(&packet[DLT_PACKET_HEADER_BYTES]);
            for (argument_index = 0U; argument_index < argument_count; argument_index++)
            {
                packet_out->arguments[argument_index] = (hal_i32)decode_u32_le(
                    &packet[DLT_PAYLOAD_OFFSET + (4U * argument_index)]);
            }
            status = HAL_OK;
        }
    }
    return status;
}
