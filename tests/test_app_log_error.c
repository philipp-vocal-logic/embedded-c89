#if !defined(APP_LOG_LEVEL) || (APP_LOG_LEVEL > 2)
#undef APP_LOG_LEVEL
#define APP_LOG_LEVEL 2
#endif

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

static void test_app_log_error_level_strips_lower_severities(void)
{
    dlt_test_bind(&fixture);
    APP_LOG_FATAL_0(0x0701U);
    APP_LOG_ERROR_1(0x0702U, -9);
    APP_LOG_WARN_0(0x0703U);
    APP_LOG_INFO_1(0x0704U, 1);
    APP_LOG_DEBUG_2(0x0705U, 2, 3);
    APP_LOG_VERBOSE_0(0x0706U);

#if APP_LOG_LEVEL >= APP_LOG_LEVEL_ERROR
    TEST_ASSERT_EQUAL_UINT8(2U, dlt_ringbuffer_count(&fixture.ring));
    DLT_TEST_ASSERT_PACKET_0(&fixture, 0U, DLT_SEVERITY_FATAL, 0x0701U);
    DLT_TEST_ASSERT_PACKET_1(&fixture, 1U, DLT_SEVERITY_ERROR, 0x0702U, -9);
#elif APP_LOG_LEVEL == APP_LOG_LEVEL_FATAL
    TEST_ASSERT_EQUAL_UINT8(1U, dlt_ringbuffer_count(&fixture.ring));
    DLT_TEST_ASSERT_PACKET_0(&fixture, 0U, DLT_SEVERITY_FATAL, 0x0701U);
#else
    TEST_ASSERT_EQUAL_UINT8(0U, dlt_ringbuffer_count(&fixture.ring));
#endif
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_app_log_error_level_strips_lower_severities);
    return UNITY_END();
}
