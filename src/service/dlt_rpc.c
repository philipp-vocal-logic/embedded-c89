#include "service/dlt_rpc.h"

static hal_bool is_rpc_ready(const dlt_rpc *rpc)
{
    return ((rpc != HAL_NULL) && (rpc->configured == HAL_TRUE)) ? HAL_TRUE : HAL_FALSE;
}
static void clear_flags(dlt_rpc *rpc)
{
    hal_u8 index;
    for (index = 0U; index < DLT_RPC_MAX_FLAGS; index++)
    {
        rpc->flag_pending[index] = HAL_FALSE;
        rpc->flag_parameter[index] = 0;
    }
}
static hal_u32 read_u32_le(const hal_u8 *buffer)
{
    return (hal_u32)buffer[0] | ((hal_u32)buffer[1] << 8U) | ((hal_u32)buffer[2] << 16U) |
           ((hal_u32)buffer[3] << 24U);
}
static void log_response(dlt_rpc *rpc, hal_u32 timestamp_ms, hal_status status, hal_i32 detail)
{
    hal_i32 arguments[2];
    dlt_severity severity = (status == HAL_OK) ? DLT_SEVERITY_INFO : DLT_SEVERITY_ERROR;
    arguments[0] = (hal_i32)status;
    arguments[1] = detail;
    (void)dlt_logger_log(rpc->logger, severity, timestamp_ms, DLT_RPC_RESPONSE_ID, arguments, 2U);
}
static hal_status execute_service(
    dlt_rpc *rpc, hal_u32 timestamp_ms, hal_u32 service_id,
    const hal_i32 *arguments, hal_u8 argument_count)
{
    hal_status status = HAL_ERR_ARG;
    hal_i32 detail = (hal_i32)service_id;
    if ((service_id == DLT_RPC_SERVICE_SWITCH_MODE) && (argument_count == 1U) &&
        ((hal_u32)arguments[0] <= (hal_u32)DLT_MODE_MANUAL))
    {
        rpc->mode = (arguments[0] == 1) ? DLT_MODE_MANUAL : DLT_MODE_NORMAL;
        clear_flags(rpc);
        detail = (hal_i32)rpc->mode;
        status = HAL_OK;
    }
    if ((service_id == DLT_RPC_SERVICE_SET_FLAG) && (argument_count == 2U) &&
        ((hal_u32)arguments[0] < DLT_RPC_MAX_FLAGS))
    {
        detail = arguments[0];
        status = (rpc->mode == DLT_MODE_MANUAL) ? HAL_OK : HAL_ERR_RANGE;
        if (status == HAL_OK)
        {
            rpc->flag_pending[(hal_u8)arguments[0]] = HAL_TRUE;
            rpc->flag_parameter[(hal_u8)arguments[0]] = arguments[1];
        }
    }
    log_response(rpc, timestamp_ms, status, detail);
    return status;
}

static hal_bool has_valid_header(const hal_u8 *packet, hal_u8 length)
{
    hal_u8 argc = (length >= DLT_PAYLOAD_OFFSET) ? packet[DLT_ARGC_OFFSET]
                                                 : (hal_u8)(DLT_MAX_ARGUMENTS + 1U);
    hal_u8 expected = (hal_u8)(DLT_PAYLOAD_OFFSET + (4U * argc));
    return ((argc <= DLT_MAX_ARGUMENTS) && (length == expected) &&
            (packet[0] == DLT_HTYP_STANDARD) && (packet[2] == 0U) && (packet[3] == expected))
               ? HAL_TRUE : HAL_FALSE;
}
static hal_status handle_packet(dlt_rpc *rpc, const hal_u8 *packet, hal_u8 length, hal_u32 timestamp_ms)
{
    hal_status status = HAL_ERR_ARG;
    if (has_valid_header(packet, length) == HAL_TRUE)
    {
        hal_u8 argc = packet[DLT_ARGC_OFFSET];
        hal_u8 index;
        hal_i32 arguments[DLT_MAX_ARGUMENTS];
        hal_u32 service_id = read_u32_le(&packet[DLT_PACKET_HEADER_BYTES]);
        for (index = 0U; index < argc; index++)
        {
            arguments[index] = (hal_i32)read_u32_le(&packet[DLT_PAYLOAD_OFFSET + (4U * index)]);
        }
        status = execute_service(rpc, timestamp_ms, service_id, arguments, argc);
    }
    else
    {
        log_response(rpc, timestamp_ms, status, 0);
    }
    return status;
}
hal_status dlt_rpc_init(dlt_rpc *rpc, dlt_logger *logger)
{
    hal_status status = HAL_ERR_ARG;
    if (rpc != HAL_NULL)
    {
        clear_flags(rpc);
        rpc->logger = logger;
        rpc->mode = DLT_MODE_NORMAL;
        rpc->configured = ((logger != HAL_NULL) && (logger->configured == HAL_TRUE)) ? HAL_TRUE : HAL_FALSE;
        status = (rpc->configured == HAL_TRUE) ? HAL_OK : HAL_ERR_ARG;
    }
    return status;
}
hal_status dlt_rpc_request(
    dlt_rpc *rpc, hal_u32 timestamp_ms, hal_u32 service_id, const hal_i32 *arguments, hal_u8 argument_count)
{
    hal_status status = HAL_ERR_ARG;
    if ((is_rpc_ready(rpc) == HAL_TRUE) && (argument_count <= DLT_MAX_ARGUMENTS) &&
        ((argument_count == 0U) || (arguments != HAL_NULL)))
    {
        status = execute_service(rpc, timestamp_ms, service_id, arguments, argument_count);
    }
    return status;
}

hal_status dlt_rpc_poll(dlt_rpc *rpc, dlt_ringbuffer *inbox, hal_u32 timestamp_ms)
{
    hal_status status = HAL_ERR_ARG;
    if ((is_rpc_ready(rpc) == HAL_TRUE) && (inbox != HAL_NULL))
    {
        hal_u8 packet[DLT_RINGBUFFER_SLOT_BYTES];
        hal_u8 length = 0U;
        hal_u8 index;
        hal_u8 count = dlt_ringbuffer_count(inbox);
        status = HAL_OK;
        for (index = 0U; index < count; index++)
        {
            (void)dlt_ringbuffer_pop(inbox, packet, &length);
            status = (handle_packet(rpc, packet, length, timestamp_ms) != HAL_OK) ? HAL_ERR_ARG : status;
        }
    }
    return status;
}

dlt_execution_mode dlt_rpc_mode(const dlt_rpc *rpc)
{
    return (is_rpc_ready(rpc) == HAL_TRUE) ? rpc->mode : DLT_MODE_NORMAL;
}

hal_bool dlt_rpc_take_flag(dlt_rpc *rpc, hal_u8 flag_id, hal_i32 *parameter_out)
{
    hal_bool taken = HAL_FALSE;
    if ((is_rpc_ready(rpc) == HAL_TRUE) && (rpc->mode == DLT_MODE_MANUAL) &&
        (flag_id < DLT_RPC_MAX_FLAGS) && (parameter_out != HAL_NULL) &&
        (rpc->flag_pending[flag_id] == HAL_TRUE))
    {
        *parameter_out = rpc->flag_parameter[flag_id];
        rpc->flag_pending[flag_id] = HAL_FALSE;
        taken = HAL_TRUE;
    }
    return taken;
}
