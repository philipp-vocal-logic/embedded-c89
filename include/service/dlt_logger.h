/* Automotive DLT v1 non-verbose diagnostic log and trace with multi-output HAL dispatch. */
#ifndef DLT_LOGGER_H
#define DLT_LOGGER_H

#include "hal/hal_types.h"
#include "service/dlt_ringbuffer.h"

#define DLT_HTYP_STANDARD 0x35U
#define DLT_ID_LENGTH 4U
#define DLT_MAX_OUTPUTS 4U
#define DLT_MAX_ARGUMENTS 4U
#define DLT_SERIAL_HEADER_BYTES 4U
#define DLT_ARGC_OFFSET 13U
#define DLT_PACKET_HEADER_BYTES 22U
#define DLT_PAYLOAD_OFFSET 26U
#define DLT_MAX_FRAME_BYTES 46U

typedef enum
{
    DLT_SEVERITY_FATAL = 1,
    DLT_SEVERITY_ERROR = 2,
    DLT_SEVERITY_WARN = 3,
    DLT_SEVERITY_INFO = 4,
    DLT_SEVERITY_DEBUG = 5,
    DLT_SEVERITY_VERBOSE = 6
} dlt_severity;

typedef enum
{
    DLT_INTERFACE_UART = 0,
    DLT_INTERFACE_RINGBUFFER = 1,
    DLT_INTERFACE_INET = 2
} dlt_interface_type;

typedef struct
{
    dlt_interface_type interface_type;
    dlt_severity max_severity;
    hal_output_fn write;
} dlt_output_config;

typedef struct
{
    hal_u8 ecu_id[DLT_ID_LENGTH];
    hal_u8 application_id[DLT_ID_LENGTH];
    hal_u8 context_id[DLT_ID_LENGTH];
    const dlt_output_config *outputs;
    dlt_ringbuffer *ring;
    hal_u8 output_count;
    hal_u8 message_counter;
    hal_u32 write_failures;
    hal_bool configured;
} dlt_logger;

hal_status dlt_logger_init(
    dlt_logger *logger,
    const hal_u8 *ecu_id,
    const hal_u8 *application_id,
    const hal_u8 *context_id,
    const dlt_output_config *outputs,
    hal_u8 output_count,
    dlt_ringbuffer *ring);

hal_status dlt_logger_log(
    dlt_logger *logger,
    dlt_severity severity,
    hal_u32 timestamp_ms,
    hal_u32 message_id,
    const hal_i32 *arguments,
    hal_u8 argument_count);

hal_u32 dlt_logger_failures(const dlt_logger *logger);

#endif /* DLT_LOGGER_H */
