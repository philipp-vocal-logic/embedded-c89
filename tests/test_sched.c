#include "min_test.h"
#include "sched/sched.h"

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

static void reset_counts(void)
{
    runs_a = 0U;
    runs_b = 0U;
    order_log = 0U;
}

/* @trace("REQ-SCHED") */
static void test_runs_at_period_and_offset(void)
{
    static const sched_task tasks[2] = {{10U, 0U, &task_a}, {10U, 5U, &task_b}};
    hal_u32 now;
    reset_counts();
    MT_CHECK(sched_init(tasks, 2U, 0U) == HAL_OK);
    for (now = 0U; now < 30U; now++)
    {
        sched_poll(now);
    }
    MT_CHECK(runs_a == 3U); /* 0, 10, 20 */
    MT_CHECK(runs_b == 3U); /* 5, 15, 25 */
    MT_CHECK(sched_overruns(0U) == 0U);
}

/* @trace("REQ-SCHED") */
static void test_due_tasks_run_in_table_order(void)
{
    static const sched_task tasks[2] = {{5U, 0U, &task_b}, {5U, 0U, &task_a}};
    reset_counts();
    MT_CHECK(sched_init(tasks, 2U, 100U) == HAL_OK);
    sched_poll(100U);
    MT_CHECK(order_log == 21U);
}

/* @trace("REQ-SCHED") */
static void test_tick_wraparound(void)
{
    static const sched_task tasks[1] = {{10U, 0U, &task_a}};
    reset_counts();
    MT_CHECK(sched_init(tasks, 1U, 0xFFFFFFFAU) == HAL_OK);
    sched_poll(0xFFFFFFFAU);
    sched_poll(0xFFFFFFFFU);
    sched_poll(3U); /* 0xFFFFFFFA + 10 wraps to 4: not yet due */
    MT_CHECK(runs_a == 1U);
    sched_poll(4U);
    MT_CHECK(runs_a == 2U);
    MT_CHECK(sched_overruns(0U) == 0U);
}

/* @trace("REQ-SCHED") */
static void test_offset_period_minus_one(void)
{
    static const sched_task tasks[1] = {{10U, 9U, &task_a}};
    reset_counts();
    MT_CHECK(sched_init(tasks, 1U, 0U) == HAL_OK);
    sched_poll(8U);
    MT_CHECK(runs_a == 0U);
    sched_poll(9U);
    MT_CHECK(runs_a == 1U);
}

/* @trace("REQ-SCHED") */
static void test_overrun_counts_and_resyncs(void)
{
    static const sched_task tasks[1] = {{10U, 0U, &task_a}};
    reset_counts();
    MT_CHECK(sched_init(tasks, 1U, 0U) == HAL_OK);
    sched_poll(0U);
    sched_poll(35U); /* due at 10, three periods late: one run, no burst */
    sched_poll(36U);
    MT_CHECK(runs_a == 2U);
    MT_CHECK(sched_overruns(0U) == 1U);
    sched_poll(45U);
    MT_CHECK(runs_a == 3U);
}

/* @trace("REQ-SCHED") */
static void test_init_rejects_invalid_tables(void)
{
    static const sched_task zero_period[1] = {{0U, 0U, &task_a}};
    static const sched_task late_offset[1] = {{10U, 10U, &task_a}};
    static const sched_task no_run[1] = {{10U, 0U, 0}};
    static const sched_task ok[1] = {{10U, 0U, &task_a}};
    MT_CHECK(sched_init(zero_period, 1U, 0U) == HAL_ERR_ARG);
    MT_CHECK(sched_init(late_offset, 1U, 0U) == HAL_ERR_ARG);
    MT_CHECK(sched_init(no_run, 1U, 0U) == HAL_ERR_ARG);
    MT_CHECK(sched_init(0, 1U, 0U) == HAL_ERR_ARG);
    MT_CHECK(sched_init(ok, 0U, 0U) == HAL_ERR_ARG);
    MT_CHECK(sched_init(ok, (hal_u8)(SCHED_MAX_TASKS + 1U), 0U) == HAL_ERR_ARG);
}

/* @trace("REQ-SCHED") */
static void test_failed_init_disables_polling(void)
{
    static const sched_task ok[1] = {{10U, 0U, &task_a}};
    static const sched_task bad[1] = {{0U, 0U, &task_a}};
    reset_counts();
    MT_CHECK(sched_init(ok, 1U, 0U) == HAL_OK);
    MT_CHECK(sched_init(bad, 1U, 0U) == HAL_ERR_ARG);
    sched_poll(0U);
    MT_CHECK(runs_a == 0U);
    MT_CHECK(sched_overruns(0U) == 0U);
}

int main(void)
{
    test_runs_at_period_and_offset();
    test_due_tasks_run_in_table_order();
    test_tick_wraparound();
    test_offset_period_minus_one();
    test_overrun_counts_and_resyncs();
    test_init_rejects_invalid_tables();
    test_failed_init_disables_polling();
    return MT_EXIT();
}
