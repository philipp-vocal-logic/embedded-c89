#include "min_test.h"
#include "port/fake_port.h"
#include "wiring/wiring.h"

/* @trace("REQ-WIRING") */
static void test_init_configures_every_signal(void)
{
    hal_u8 index;
    fake_port_reset();
    MT_CHECK(wiring_init() == HAL_OK);
    for (index = 0U; index < WIRING_SIGNAL_COUNT; index++)
    {
        MT_CHECK(fake_port_is_configured(WIRING_SIGNALS[index]->pin) == HAL_TRUE);
    }
    MT_CHECK(fake_port_pull(WIRING_BTN_USER.pin) == HAL_PULL_UP);
}

/* @trace("REQ-WIRING") */
static void test_task_table_is_schedulable(void)
{
    MT_CHECK(WIRING_TASK_COUNT <= SCHED_MAX_TASKS);
    MT_CHECK(sched_init(WIRING_TASKS, WIRING_TASK_COUNT, 0U) == HAL_OK);
}

/* @trace("REQ-WIRING") */
static void test_init_stops_on_faulty_pin(void)
{
    fake_port_reset();
    fake_port_set_fault(WIRING_SIGNALS[0]->pin, HAL_TRUE);
    MT_CHECK(wiring_init() == HAL_ERR_PIN);
    MT_CHECK(fake_port_is_configured(WIRING_SIGNALS[1]->pin) == HAL_FALSE);
}

int main(void)
{
    test_init_configures_every_signal();
    test_task_table_is_schedulable();
    test_init_stops_on_faulty_pin();
    return MT_EXIT();
}
