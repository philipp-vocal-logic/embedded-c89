/* Compile-time filtered application logging macros backed by DLT v1. */
#ifndef APP_LOG_H
#define APP_LOG_H

#include "hal/hal_types.h"

#define APP_LOG_LEVEL_OFF 0
#define APP_LOG_LEVEL_FATAL 1
#define APP_LOG_LEVEL_ERROR 2
#define APP_LOG_LEVEL_WARN 3
#define APP_LOG_LEVEL_INFO 4
#define APP_LOG_LEVEL_DEBUG 5
#define APP_LOG_LEVEL_VERBOSE 6

#ifndef APP_LOG_LEVEL
#define APP_LOG_LEVEL APP_LOG_LEVEL_VERBOSE
#endif

#if (APP_LOG_LEVEL < APP_LOG_LEVEL_OFF) || (APP_LOG_LEVEL > APP_LOG_LEVEL_VERBOSE)
#error "APP_LOG_LEVEL must be within APP_LOG_LEVEL_OFF..APP_LOG_LEVEL_VERBOSE"
#endif

/* DLT message identifiers for internal application state and fault tracing. */
#define APP_TRACE_HEARTBEAT_INIT 0x0101U
#define APP_TRACE_HEARTBEAT_STATE 0x0102U
#define APP_TRACE_HEARTBEAT_FAULT 0x0103U
#define APP_TRACE_BUTTON_INIT 0x0201U
#define APP_TRACE_BUTTON_STATE 0x0202U
#define APP_TRACE_BUTTON_FAULT 0x0203U

#if APP_LOG_LEVEL > APP_LOG_LEVEL_OFF
#include "service/dlt_logger.h"

void app_log_bind(dlt_logger *logger);
void app_log_write_0(dlt_severity severity, hal_u32 message_id);
void app_log_write_1(dlt_severity severity, hal_u32 message_id, hal_i32 first);
void app_log_write_2(
    dlt_severity severity, hal_u32 message_id, hal_i32 first, hal_i32 second);

#define APP_LOG_BIND(logger) app_log_bind((logger))
#else
#define APP_LOG_BIND(logger) ((void)0)
#endif

#if APP_LOG_LEVEL >= APP_LOG_LEVEL_FATAL
#define APP_LOG_FATAL_0(message_id) app_log_write_0(DLT_SEVERITY_FATAL, (message_id))
#define APP_LOG_FATAL_1(message_id, first) \
    app_log_write_1(DLT_SEVERITY_FATAL, (message_id), (first))
#define APP_LOG_FATAL_2(message_id, first, second) \
    app_log_write_2(DLT_SEVERITY_FATAL, (message_id), (first), (second))
#else
#define APP_LOG_FATAL_0(message_id) ((void)0)
#define APP_LOG_FATAL_1(message_id, first) ((void)0)
#define APP_LOG_FATAL_2(message_id, first, second) ((void)0)
#endif

#if APP_LOG_LEVEL >= APP_LOG_LEVEL_ERROR
#define APP_LOG_ERROR_0(message_id) app_log_write_0(DLT_SEVERITY_ERROR, (message_id))
#define APP_LOG_ERROR_1(message_id, first) \
    app_log_write_1(DLT_SEVERITY_ERROR, (message_id), (first))
#define APP_LOG_ERROR_2(message_id, first, second) \
    app_log_write_2(DLT_SEVERITY_ERROR, (message_id), (first), (second))
#else
#define APP_LOG_ERROR_0(message_id) ((void)0)
#define APP_LOG_ERROR_1(message_id, first) ((void)0)
#define APP_LOG_ERROR_2(message_id, first, second) ((void)0)
#endif

#if APP_LOG_LEVEL >= APP_LOG_LEVEL_WARN
#define APP_LOG_WARN_0(message_id) app_log_write_0(DLT_SEVERITY_WARN, (message_id))
#define APP_LOG_WARN_1(message_id, first) \
    app_log_write_1(DLT_SEVERITY_WARN, (message_id), (first))
#define APP_LOG_WARN_2(message_id, first, second) \
    app_log_write_2(DLT_SEVERITY_WARN, (message_id), (first), (second))
#else
#define APP_LOG_WARN_0(message_id) ((void)0)
#define APP_LOG_WARN_1(message_id, first) ((void)0)
#define APP_LOG_WARN_2(message_id, first, second) ((void)0)
#endif

#if APP_LOG_LEVEL >= APP_LOG_LEVEL_INFO
#define APP_LOG_INFO_0(message_id) app_log_write_0(DLT_SEVERITY_INFO, (message_id))
#define APP_LOG_INFO_1(message_id, first) \
    app_log_write_1(DLT_SEVERITY_INFO, (message_id), (first))
#define APP_LOG_INFO_2(message_id, first, second) \
    app_log_write_2(DLT_SEVERITY_INFO, (message_id), (first), (second))
#else
#define APP_LOG_INFO_0(message_id) ((void)0)
#define APP_LOG_INFO_1(message_id, first) ((void)0)
#define APP_LOG_INFO_2(message_id, first, second) ((void)0)
#endif

#if APP_LOG_LEVEL >= APP_LOG_LEVEL_DEBUG
#define APP_LOG_DEBUG_0(message_id) app_log_write_0(DLT_SEVERITY_DEBUG, (message_id))
#define APP_LOG_DEBUG_1(message_id, first) \
    app_log_write_1(DLT_SEVERITY_DEBUG, (message_id), (first))
#define APP_LOG_DEBUG_2(message_id, first, second) \
    app_log_write_2(DLT_SEVERITY_DEBUG, (message_id), (first), (second))
#else
#define APP_LOG_DEBUG_0(message_id) ((void)0)
#define APP_LOG_DEBUG_1(message_id, first) ((void)0)
#define APP_LOG_DEBUG_2(message_id, first, second) ((void)0)
#endif

#if APP_LOG_LEVEL >= APP_LOG_LEVEL_VERBOSE
#define APP_LOG_VERBOSE_0(message_id) app_log_write_0(DLT_SEVERITY_VERBOSE, (message_id))
#define APP_LOG_VERBOSE_1(message_id, first) \
    app_log_write_1(DLT_SEVERITY_VERBOSE, (message_id), (first))
#define APP_LOG_VERBOSE_2(message_id, first, second) \
    app_log_write_2(DLT_SEVERITY_VERBOSE, (message_id), (first), (second))
#else
#define APP_LOG_VERBOSE_0(message_id) ((void)0)
#define APP_LOG_VERBOSE_1(message_id, first) ((void)0)
#define APP_LOG_VERBOSE_2(message_id, first, second) ((void)0)
#endif

#endif /* APP_LOG_H */
