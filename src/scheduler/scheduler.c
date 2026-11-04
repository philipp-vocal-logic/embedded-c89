#include "scheduler/scheduler.h"

#define SCHEDULER_HALF_RANGE 0x80000000U

static const scheduler_task *scheduler_table = HAL_NULL;
static hal_u8 scheduler_count = 0U;
static hal_u32 scheduler_next_ms[SCHEDULER_MAX_TASKS];
static hal_u32 scheduler_late[SCHEDULER_MAX_TASKS];

/* True when now_ms is at or after due_ms, modulo 2^32. */
static hal_bool is_due(hal_u32 now_ms, hal_u32 due_ms)
{
    return ((hal_u32)(now_ms - due_ms) < SCHEDULER_HALF_RANGE) ? HAL_TRUE : HAL_FALSE;
}

static hal_bool is_valid(const scheduler_task *task)
{
    return ((task->run != HAL_NULL) && (task->period_ms > 0U) &&
            (task->offset_ms < task->period_ms))
               ? HAL_TRUE
               : HAL_FALSE;
}

hal_status scheduler_init(const scheduler_task *tasks, hal_u8 count, hal_u32 now_ms)
{
    hal_u8 index;
    hal_status status = HAL_OK;
    scheduler_count = 0U;
    if ((tasks == HAL_NULL) || (count == 0U) || (count > SCHEDULER_MAX_TASKS))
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
            scheduler_next_ms[index] = now_ms + tasks[index].offset_ms;
            scheduler_late[index] = 0U;
        }
    }
    if (status == HAL_OK)
    {
        scheduler_table = tasks;
        scheduler_count = count;
    }
    return status;
}

void scheduler_poll(hal_u32 now_ms)
{
    hal_u8 index;
    for (index = 0U; index < scheduler_count; index++)
    {
        if (is_due(now_ms, scheduler_next_ms[index]) == HAL_TRUE)
        {
            scheduler_table[index].run();
            scheduler_next_ms[index] += scheduler_table[index].period_ms;
            if (is_due(now_ms, scheduler_next_ms[index]) == HAL_TRUE)
            {
                /* A full period or more behind: count and resync, no catch-up burst. */
                scheduler_late[index]++;
                scheduler_next_ms[index] = now_ms + scheduler_table[index].period_ms;
            }
        }
    }
}

hal_u32 scheduler_overruns(hal_u8 index)
{
    return (index < scheduler_count) ? scheduler_late[index] : 0U;
}
