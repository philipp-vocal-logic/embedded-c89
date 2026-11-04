/* Static cooperative scheduler: fixed task table, no heap, no RTOS. */
#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "hal/hal_types.h"

#define SCHEDULER_MAX_TASKS 8U

typedef void (*scheduler_run_fn)(void);

typedef struct
{
    hal_u32 period_ms;
    hal_u32 offset_ms;
    scheduler_run_fn run;
} scheduler_task;

/* Rejects NULL table, count 0 or > SCHEDULER_MAX_TASKS, period 0,
 * offset >= period and NULL run functions with HAL_ERR_ARG. */
hal_status scheduler_init(const scheduler_task *tasks, hal_u8 count, hal_u32 now_ms);

/* Runs every due task once, in table order. Wrap-around safe. */
void scheduler_poll(hal_u32 now_ms);

/* Number of times a task was a full period or more late (0 if index invalid). */
hal_u32 scheduler_overruns(hal_u8 index);

#endif /* SCHEDULER_H */
