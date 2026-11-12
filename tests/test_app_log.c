#include "app/app_log.h"
#include "dlt_test_support.h"
#include "min_test.h"
#include "port/fake_port.h"

static dlt_test_fixture fixture;

void setUp(void)
{
    fake_port_reset();
    dlt_test_reset(&fixture);
}

void tearDown(void)
{
}

static void test_app_log_ignores_events_when_unbound(void)
{
    APP_LOG_BIND(HAL_NULL);
    APP_LOG_FATAL_0(0x0501U);
    APP_LOG_ERROR_1(0x0502U, -3);
    APP_LOG_INFO_2(0x0503U, 4, 5);
    TEST_ASSERT_EQUAL_UINT8(0U, dlt_ringbuffer_count(&fixture.ring));
}

static void test_app_log_encodes_severities_arities_and_timestamps(void)
{
#if APP_LOG_LEVEL >= APP_LOG_LEVEL_VERBOSE
    dlt_test_packet packet;
#endif
    dlt_test_bind_logger(&fixture);
    fake_port_set_tick(120U);
    APP_LOG_FATAL_0(0x0601U);
    fake_port_set_tick(250U);
    APP_LOG_ERROR_1(0x0602U, -42);
    fake_port_set_tick(375U);
    APP_LOG_WARN_2(0x0603U, 7, -8);
    fake_port_set_tick(500U);
    APP_LOG_INFO_0(0x0604U);
    fake_port_set_tick(625U);
    APP_LOG_DEBUG_1(0x0605U, 99);
    fake_port_set_tick(750U);
    APP_LOG_VERBOSE_2(0x0606U, -100, 200);

#if APP_LOG_LEVEL >= APP_LOG_LEVEL_VERBOSE
    TEST_ASSERT_EQUAL_UINT8(6U, dlt_ringbuffer_count(&fixture.ring));
    DLT_TEST_ASSERT_PACKET_0(&fixture, 0U, DLT_SEVERITY_FATAL, 0x0601U);
    DLT_TEST_ASSERT_PACKET_1(&fixture, 1U, DLT_SEVERITY_ERROR, 0x0602U, -42);
    DLT_TEST_ASSERT_PACKET_2(&fixture, 2U, DLT_SEVERITY_WARN, 0x0603U, 7, -8);
    DLT_TEST_ASSERT_PACKET_0(&fixture, 3U, DLT_SEVERITY_INFO, 0x0604U);
    DLT_TEST_ASSERT_PACKET_1(&fixture, 4U, DLT_SEVERITY_DEBUG, 0x0605U, 99);
    DLT_TEST_ASSERT_PACKET_2(&fixture, 5U, DLT_SEVERITY_VERBOSE, 0x0606U, -100, 200);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_test_read_packet(&fixture, 0U, &packet));
    TEST_ASSERT_EQUAL_UINT32(120U, packet.timestamp_ms);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, dlt_test_read_packet(&fixture, 5U, &packet));
    TEST_ASSERT_EQUAL_UINT32(750U, packet.timestamp_ms);
#elif APP_LOG_LEVEL == APP_LOG_LEVEL_OFF
    TEST_ASSERT_EQUAL_UINT8(0U, dlt_ringbuffer_count(&fixture.ring));
#else
    TEST_ASSERT_EQUAL_UINT8((hal_u8)APP_LOG_LEVEL, dlt_ringbuffer_count(&fixture.ring));
#endif
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_app_log_ignores_events_when_unbound);
    RUN_TEST(test_app_log_encodes_severities_arities_and_timestamps);
    return UNITY_END();
}
