/* DLT remote procedure call handler with mode control and deferred task flags. */
#ifndef DLT_RPC_H
#define DLT_RPC_H

#include "hal/hal_types.h"
#include "service/dlt_logger.h"
#include "service/dlt_ringbuffer.h"

#define DLT_RPC_MAX_FLAGS 4U
#define DLT_RPC_SERVICE_SWITCH_MODE 0x0301U
#define DLT_RPC_SERVICE_SET_FLAG 0x0302U
#define DLT_RPC_RESPONSE_ID 0x03FFU

typedef enum
{
    DLT_MODE_NORMAL = 0,
    DLT_MODE_MANUAL = 1
} dlt_execution_mode;

typedef struct
{
    dlt_logger *logger;
    dlt_execution_mode mode;
    hal_bool flag_pending[DLT_RPC_MAX_FLAGS];
    hal_i32 flag_parameter[DLT_RPC_MAX_FLAGS];
    hal_bool configured;
} dlt_rpc;

hal_status dlt_rpc_init(dlt_rpc *rpc, dlt_logger *logger);
hal_status dlt_rpc_request(
    dlt_rpc *rpc,
    hal_u32 timestamp_ms,
    hal_u32 service_id,
    const hal_i32 *arguments,
    hal_u8 argument_count);
hal_status dlt_rpc_poll(dlt_rpc *rpc, dlt_ringbuffer *inbox, hal_u32 timestamp_ms);
dlt_execution_mode dlt_rpc_mode(const dlt_rpc *rpc);
hal_bool dlt_rpc_take_flag(dlt_rpc *rpc, hal_u8 flag_id, hal_i32 *parameter_out);

#endif /* DLT_RPC_H */
