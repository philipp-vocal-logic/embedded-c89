#include "min_test.h"
#include "port/fake_port.h"
#include "wiring/wiring.h"

void setUp(void)
{
    fake_port_reset();
}

void tearDown(void)
{
}

/* @trace("REQ-WIRING") */
static void test_init_configures_every_signal(void)
{
    hal_u8 index;
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, wiring_init());
    for (index = 0U; index < WIRING_SIGNAL_COUNT; index++)
    {
        TEST_ASSERT_TRUE(fake_port_is_configured(WIRING_SIGNALS[index]->pin) == HAL_TRUE);
    }
    TEST_ASSERT_TRUE(fake_port_pull(WIRING_BUTTON_USER.pin) == HAL_PULL_UP);
}

/* @trace("REQ-WIRING") */
static void test_task_table_is_schedulable(void)
{
    TEST_ASSERT_TRUE(WIRING_TASK_COUNT <= SCHEDULER_MAX_TASKS);
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, scheduler_init(WIRING_TASKS, WIRING_TASK_COUNT, 0U));
}

/* @trace("REQ-WIRING") */
static void test_init_stops_on_faulty_pin(void)
{
    fake_port_set_fault(WIRING_SIGNALS[0]->pin, HAL_TRUE);
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_PIN, wiring_init());
    TEST_ASSERT_TRUE(fake_port_is_configured(WIRING_SIGNALS[1]->pin) == HAL_FALSE);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_init_configures_every_signal);
    RUN_TEST(test_task_table_is_schedulable);
    RUN_TEST(test_init_stops_on_faulty_pin);
    return UNITY_END();
}
