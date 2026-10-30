#include "sched/sched.h"

#define SCHED_HALF_RANGE 0x80000000U

static const sched_task *sched_table = HAL_NULL;
static hal_u8 sched_count = 0U;
static hal_u32 sched_next_ms[SCHED_MAX_TASKS];
static hal_u32 sched_late[SCHED_MAX_TASKS];

/* True when now_ms is at or after due_ms, modulo 2^32. */
static hal_bool is_due(hal_u32 now_ms, hal_u32 due_ms)
{
    return ((hal_u32)(now_ms - due_ms) < SCHED_HALF_RANGE) ? HAL_TRUE : HAL_FALSE;
}

static hal_bool is_valid(const sched_task *task)
{
    return ((task->run != HAL_NULL) && (task->period_ms > 0U) &&
            (task->offset_ms < task->period_ms))
               ? HAL_TRUE
               : HAL_FALSE;
}

hal_status sched_init(const sched_task *tasks, hal_u8 count, hal_u32 now_ms)
{
    hal_u8 index;
    hal_status status = HAL_OK;
    sched_count = 0U;
    if ((tasks == HAL_NULL) || (count == 0U) || (count > SCHED_MAX_TASKS))
    {
        status = HAL_ERR_ARG;
    }
    for (index = 0U; (status == HAL_OK) && (index < count); index++)
    {
        if (is_valid(&tasks[index]) == HAL_FALSE)
        {
            status = HAL_ERR_ARG;
        }
        else
        {
            sched_next_ms[index] = now_ms + tasks[index].offset_ms;
            sched_late[index] = 0U;
        }
    }
    if (status == HAL_OK)
    {
        sched_table = tasks;
        sched_count = count;
    }
    return status;
}

void sched_poll(hal_u32 now_ms)
{
    hal_u8 index;
    for (index = 0U; index < sched_count; index++)
    {
        if (is_due(now_ms, sched_next_ms[index]) == HAL_TRUE)
        {
            sched_table[index].run();
            sched_next_ms[index] += sched_table[index].period_ms;
            if (is_due(now_ms, sched_next_ms[index]) == HAL_TRUE)
            {
                /* A full period or more behind: count and resync, no catch-up burst. */
                sched_late[index]++;
                sched_next_ms[index] = now_ms + sched_table[index].period_ms;
            }
        }
    }
}

hal_u32 sched_overruns(hal_u8 index)
{
    return (index < sched_count) ? sched_late[index] : 0U;
}
