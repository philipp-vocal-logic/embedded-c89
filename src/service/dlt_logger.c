#include "service/dlt_logger.h"

static void copy_identifier(hal_u8 *destination, const hal_u8 *source)
{
    hal_u8 index;
    for (index = 0U; index < DLT_ID_LENGTH; index++)
    {
        destination[index] = source[index];
    }
}
static void write_u32_le(hal_u8 *buffer, hal_u32 word)
{
    buffer[0] = (hal_u8)(word & 0xFFU);
    buffer[1] = (hal_u8)((word >> 8U) & 0xFFU);
    buffer[2] = (hal_u8)((word >> 16U) & 0xFFU);
    buffer[3] = (hal_u8)((word >> 24U) & 0xFFU);
}

static hal_u8 encode_frame(
    dlt_logger *logger, dlt_severity severity, hal_u32 timestamp_ms, hal_u32 message_id,
    const hal_i32 *arguments, hal_u8 argument_count, hal_u8 *frame)
{
    hal_u8 index;
    hal_u32 ticks = timestamp_ms * HAL_DLT_TICKS_PER_MS;
    hal_u8 packet_length = (hal_u8)(DLT_PAYLOAD_OFFSET + (4U * argument_count));
    frame[0] = (hal_u8)'D';
    frame[1] = (hal_u8)'L';
    frame[2] = (hal_u8)'S';
    frame[3] = 0x01U;
    frame[4] = DLT_HTYP_STANDARD;
    frame[5] = logger->message_counter;
    logger->message_counter = (hal_u8)(logger->message_counter + 1U);
    frame[6] = 0U;
    frame[7] = packet_length;
    copy_identifier(&frame[8], logger->ecu_id);
    frame[12] = (hal_u8)((ticks >> 24U) & 0xFFU);
    frame[13] = (hal_u8)((ticks >> 16U) & 0xFFU);
    frame[14] = (hal_u8)((ticks >> 8U) & 0xFFU);
    frame[15] = (hal_u8)(ticks & 0xFFU);
    frame[16] = (hal_u8)((hal_u32)severity << 4U);
    frame[DLT_SERIAL_HEADER_BYTES + DLT_ARGC_OFFSET] = argument_count;
    copy_identifier(&frame[18], logger->application_id);
    copy_identifier(&frame[22], logger->context_id);
    write_u32_le(&frame[DLT_SERIAL_HEADER_BYTES + DLT_PACKET_HEADER_BYTES], message_id);
    for (index = 0U; index < argument_count; index++)
    {
        write_u32_le(
            &frame[DLT_SERIAL_HEADER_BYTES + DLT_PAYLOAD_OFFSET + (4U * index)],
            (hal_u32)arguments[index]);
    }
    return packet_length;
}

static hal_status write_to_output(
    dlt_logger *logger, const dlt_output_config *output, const hal_u8 *frame, hal_u8 packet_length)
{
    const hal_u8 *slice =
        (output->interface_type == DLT_INTERFACE_UART) ? frame : &frame[DLT_SERIAL_HEADER_BYTES];
    hal_u8 slice_length = (output->interface_type == DLT_INTERFACE_UART)
                              ? (hal_u8)(packet_length + DLT_SERIAL_HEADER_BYTES) : packet_length;
    return (output->write != HAL_NULL) ? output->write(slice, slice_length)
                                       : dlt_ringbuffer_push(logger->ring, slice, slice_length);
}

static hal_status dispatch_frame(
    dlt_logger *logger, dlt_severity severity, const hal_u8 *frame, hal_u8 packet_length)
{
    hal_u8 index;
    hal_status status = HAL_OK;
    for (index = 0U; index < logger->output_count; index++)
    {
        const dlt_output_config *output = &logger->outputs[index];
        if ((hal_u32)severity <= (hal_u32)output->max_severity)
        {
            hal_status write_status = write_to_output(logger, output, frame, packet_length);
            if (write_status != HAL_OK)
            {
                logger->write_failures++;
                status = write_status;
            }
        }
    }
    return status;
}

static hal_bool has_valid_outputs(
    const dlt_output_config *outputs, hal_u8 output_count, const dlt_ringbuffer *ring)
{
    hal_u8 index;
    hal_bool valid =
        ((outputs != HAL_NULL) && (output_count > 0U) && (output_count <= DLT_MAX_OUTPUTS))
            ? HAL_TRUE : HAL_FALSE;
    for (index = 0U; (valid == HAL_TRUE) && (index < output_count); index++)
    {
        valid = ((outputs[index].write != HAL_NULL) || (ring != HAL_NULL)) ? HAL_TRUE : HAL_FALSE;
    }
    return valid;
}
hal_status dlt_logger_init(
    dlt_logger *logger, const hal_u8 *ecu_id, const hal_u8 *application_id,
    const hal_u8 *context_id, const dlt_output_config *outputs, hal_u8 output_count,
    dlt_ringbuffer *ring)
{
    hal_status status = HAL_ERR_ARG;
    hal_bool has_ids =
        ((ecu_id != HAL_NULL) && (application_id != HAL_NULL) && (context_id != HAL_NULL))
            ? HAL_TRUE : HAL_FALSE;
    if (logger != HAL_NULL)
    {
        logger->configured = HAL_FALSE;
        logger->write_failures = 0U;
    }
    if ((logger != HAL_NULL) && (has_ids == HAL_TRUE) &&
        (has_valid_outputs(outputs, output_count, ring) == HAL_TRUE))
    {
        copy_identifier(logger->ecu_id, ecu_id);
        copy_identifier(logger->application_id, application_id);
        copy_identifier(logger->context_id, context_id);
        logger->outputs = outputs;
        logger->ring = ring;
        logger->output_count = output_count;
        logger->message_counter = 0U;
        logger->configured = HAL_TRUE;
        status = HAL_OK;
    }
    return status;
}

hal_status dlt_logger_log(
    dlt_logger *logger, dlt_severity severity, hal_u32 timestamp_ms, hal_u32 message_id,
    const hal_i32 *arguments, hal_u8 argument_count)
{
    hal_status status = HAL_ERR_ARG;
    if ((logger != HAL_NULL) && (logger->configured == HAL_TRUE) &&
        (argument_count <= DLT_MAX_ARGUMENTS) &&
        ((argument_count == 0U) || (arguments != HAL_NULL)))
    {
        hal_u8 frame[DLT_MAX_FRAME_BYTES];
        hal_u8 packet_length = encode_frame(
            logger, severity, timestamp_ms, message_id, arguments, argument_count, frame);
        status = dispatch_frame(logger, severity, frame, packet_length);
    }
    return status;
}

hal_u32 dlt_logger_failures(const dlt_logger *logger)
{
    return ((logger != HAL_NULL) && (logger->configured == HAL_TRUE)) ? logger->write_failures : 0U;
}
