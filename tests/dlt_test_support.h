/* Shared DLT ringbuffer, logger and RPC test fixture and packet decoder. */
#ifndef DLT_TEST_SUPPORT_H
#define DLT_TEST_SUPPORT_H

#include "service/dlt_rpc.h"

typedef struct
{
    dlt_ringbuffer ring;
    dlt_logger logger;
    dlt_rpc rpc;
} dlt_test_fixture;

typedef struct
{
    hal_u8 severity;
    hal_u8 argument_count;
    hal_u32 timestamp_ms;
    hal_u32 message_id;
    hal_i32 arguments[DLT_MAX_ARGUMENTS];
} dlt_test_packet;

void dlt_test_reset(dlt_test_fixture *fixture);
void dlt_test_bind(dlt_test_fixture *fixture);
void dlt_test_bind_logger(dlt_test_fixture *fixture);
hal_status dlt_test_read_packet(
    const dlt_test_fixture *fixture, hal_u8 index, dlt_test_packet *packet_out);

#define DLT_TEST_ASSERT_PACKET_0(fixture_ptr, slot_index, expected_severity, expected_id) \
    do                                                                                    \
    {                                                                                     \
        dlt_test_packet dlt_decoded_packet;                                               \
        TEST_ASSERT_EQUAL_STATUS(                                                         \
            HAL_OK, dlt_test_read_packet((fixture_ptr), (slot_index), &dlt_decoded_packet)); \
        TEST_ASSERT_EQUAL_UINT8((hal_u8)(expected_severity), dlt_decoded_packet.severity); \
        TEST_ASSERT_EQUAL_UINT8(0U, dlt_decoded_packet.argument_count);                   \
        TEST_ASSERT_EQUAL_UINT32((expected_id), dlt_decoded_packet.message_id);           \
    } while (0)

#define DLT_TEST_ASSERT_PACKET_1(                                                         \
    fixture_ptr, slot_index, expected_severity, expected_id, expected_first)              \
    do                                                                                    \
    {                                                                                     \
        dlt_test_packet dlt_decoded_packet;                                               \
        TEST_ASSERT_EQUAL_STATUS(                                                         \
            HAL_OK, dlt_test_read_packet((fixture_ptr), (slot_index), &dlt_decoded_packet)); \
        TEST_ASSERT_EQUAL_UINT8((hal_u8)(expected_severity), dlt_decoded_packet.severity); \
        TEST_ASSERT_EQUAL_UINT8(1U, dlt_decoded_packet.argument_count);                   \
        TEST_ASSERT_EQUAL_UINT32((expected_id), dlt_decoded_packet.message_id);           \
        TEST_ASSERT_EQUAL_INT32((expected_first), dlt_decoded_packet.arguments[0]);       \
    } while (0)

#define DLT_TEST_ASSERT_PACKET_2(                                                         \
    fixture_ptr, slot_index, expected_severity, expected_id, expected_first, expected_second) \
    do                                                                                    \
    {                                                                                     \
        dlt_test_packet dlt_decoded_packet;                                               \
        TEST_ASSERT_EQUAL_STATUS(                                                         \
            HAL_OK, dlt_test_read_packet((fixture_ptr), (slot_index), &dlt_decoded_packet)); \
        TEST_ASSERT_EQUAL_UINT8((hal_u8)(expected_severity), dlt_decoded_packet.severity); \
        TEST_ASSERT_EQUAL_UINT8(2U, dlt_decoded_packet.argument_count);                   \
        TEST_ASSERT_EQUAL_UINT32((expected_id), dlt_decoded_packet.message_id);           \
        TEST_ASSERT_EQUAL_INT32((expected_first), dlt_decoded_packet.arguments[0]);       \
        TEST_ASSERT_EQUAL_INT32((expected_second), dlt_decoded_packet.arguments[1]);      \
    } while (0)

#endif /* DLT_TEST_SUPPORT_H */
