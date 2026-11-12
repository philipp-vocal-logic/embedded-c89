#undef APP_LOG_LEVEL
#define APP_LOG_LEVEL 0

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

static void test_app_log_off_level_strips_all_macros(void)
{
    dlt_test_bind(&fixture);
    APP_LOG_BIND(&fixture.logger);
    APP_LOG_FATAL_0(0x0801U);
    APP_LOG_FATAL_1(0x0802U, 1);
    APP_LOG_FATAL_2(0x0803U, 1, 2);
    APP_LOG_ERROR_0(0x0804U);
    APP_LOG_ERROR_1(0x0805U, 3);
    APP_LOG_ERROR_2(0x0806U, 3, 4);
    APP_LOG_WARN_0(0x0807U);
    APP_LOG_WARN_1(0x0808U, 5);
    APP_LOG_WARN_2(0x0809U, 5, 6);
    APP_LOG_INFO_0(0x080AU);
    APP_LOG_INFO_1(0x080BU, 7);
    APP_LOG_INFO_2(0x080CU, 7, 8);
    APP_LOG_DEBUG_0(0x080DU);
    APP_LOG_DEBUG_1(0x080EU, 9);
    APP_LOG_DEBUG_2(0x080FU, 9, 10);
    APP_LOG_VERBOSE_0(0x0810U);
    APP_LOG_VERBOSE_1(0x0811U, 11);
    APP_LOG_VERBOSE_2(0x0812U, 11, 12);
    TEST_ASSERT_EQUAL_UINT8(0U, dlt_ringbuffer_count(&fixture.ring));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_app_log_off_level_strips_all_macros);
    return UNITY_END();
}
