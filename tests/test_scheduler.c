#include "min_test.h"
#include "scheduler/scheduler.h"

static unsigned int runs_a = 0U;
static unsigned int runs_b = 0U;
static unsigned int order_log = 0U;

static void task_a(void)
{
    runs_a++;
    order_log = (order_log * 10U) + 1U;
}

static void task_b(void)
{
    runs_b++;
    order_log = (order_log * 10U) + 2U;
}

void setUp(void)
{
    runs_a = 0U;
    runs_b = 0U;
    order_log = 0U;
}

void tearDown(void)
{
}

/* @trace("REQ-SCHED") */
static void test_runs_at_period_and_offset(void)
{
    static const scheduler_task tasks[2] = {{10U, 0U, &task_a}, {10U, 5U, &task_b}};
    hal_u32 now;
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, scheduler_init(tasks, 2U, 0U));
    for (now = 0U; now < 30U; now++)
    {
        scheduler_poll(now);
    }
    TEST_ASSERT_EQUAL_UINT32(3U, runs_a); /* 0, 10, 20 */
    TEST_ASSERT_EQUAL_UINT32(3U, runs_b); /* 5, 15, 25 */
    TEST_ASSERT_EQUAL_UINT32(0U, scheduler_overruns(0U));
}

/* @trace("REQ-SCHED") */
static void test_due_tasks_run_in_table_order(void)
{
    static const scheduler_task tasks[2] = {{5U, 0U, &task_b}, {5U, 0U, &task_a}};
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, scheduler_init(tasks, 2U, 100U));
    scheduler_poll(100U);
    TEST_ASSERT_EQUAL_UINT32(21U, order_log);
}

/* @trace("REQ-SCHED") */
static void test_tick_wraparound(void)
{
    static const scheduler_task tasks[1] = {{10U, 0U, &task_a}};
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, scheduler_init(tasks, 1U, 0xFFFFFFFAU));
    scheduler_poll(0xFFFFFFFAU);
    scheduler_poll(0xFFFFFFFFU);
    scheduler_poll(3U); /* 0xFFFFFFFA + 10 wraps to 4: not yet due */
    TEST_ASSERT_EQUAL_UINT32(1U, runs_a);
    scheduler_poll(4U);
    TEST_ASSERT_EQUAL_UINT32(2U, runs_a);
    TEST_ASSERT_EQUAL_UINT32(0U, scheduler_overruns(0U));
}

/* @trace("REQ-SCHED") */
static void test_offset_period_minus_one(void)
{
    static const scheduler_task tasks[1] = {{10U, 9U, &task_a}};
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, scheduler_init(tasks, 1U, 0U));
    scheduler_poll(8U);
    TEST_ASSERT_EQUAL_UINT32(0U, runs_a);
    scheduler_poll(9U);
    TEST_ASSERT_EQUAL_UINT32(1U, runs_a);
}

/* @trace("REQ-SCHED") */
static void test_overrun_counts_and_resyncs(void)
{
    static const scheduler_task tasks[1] = {{10U, 0U, &task_a}};
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, scheduler_init(tasks, 1U, 0U));
    scheduler_poll(0U);
    scheduler_poll(35U); /* due at 10, three periods late: one run, no burst */
    scheduler_poll(36U);
    TEST_ASSERT_EQUAL_UINT32(2U, runs_a);
    TEST_ASSERT_EQUAL_UINT32(1U, scheduler_overruns(0U));
    scheduler_poll(45U);
    TEST_ASSERT_EQUAL_UINT32(3U, runs_a);
}

/* @trace("REQ-SCHED") */
static void test_init_rejects_invalid_tables(void)
{
    static const scheduler_task zero_period[1] = {{0U, 0U, &task_a}};
    static const scheduler_task late_offset[1] = {{10U, 10U, &task_a}};
    static const scheduler_task no_run[1] = {{10U, 0U, HAL_NULL}};
    static const scheduler_task ok[1] = {{10U, 0U, &task_a}};
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, scheduler_init(zero_period, 1U, 0U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, scheduler_init(late_offset, 1U, 0U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, scheduler_init(no_run, 1U, 0U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, scheduler_init(HAL_NULL, 1U, 0U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, scheduler_init(ok, 0U, 0U));
    TEST_ASSERT_EQUAL_STATUS(
        HAL_ERR_ARG, scheduler_init(ok, (hal_u8)(SCHEDULER_MAX_TASKS + 1U), 0U));
}

/* @trace("REQ-SCHED") */
static void test_failed_init_disables_polling(void)
{
    static const scheduler_task ok[1] = {{10U, 0U, &task_a}};
    static const scheduler_task bad[1] = {{0U, 0U, &task_a}};
    TEST_ASSERT_EQUAL_STATUS(HAL_OK, scheduler_init(ok, 1U, 0U));
    TEST_ASSERT_EQUAL_STATUS(HAL_ERR_ARG, scheduler_init(bad, 1U, 0U));
    scheduler_poll(0U);
    TEST_ASSERT_EQUAL_UINT32(0U, runs_a);
    TEST_ASSERT_EQUAL_UINT32(0U, scheduler_overruns(0U));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_runs_at_period_and_offset);
    RUN_TEST(test_due_tasks_run_in_table_order);
    RUN_TEST(test_tick_wraparound);
    RUN_TEST(test_offset_period_minus_one);
    RUN_TEST(test_overrun_counts_and_resyncs);
    RUN_TEST(test_init_rejects_invalid_tables);
    RUN_TEST(test_failed_init_disables_polling);
    return UNITY_END();
}
