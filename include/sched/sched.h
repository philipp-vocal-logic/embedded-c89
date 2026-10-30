/* Static cooperative scheduler: fixed task table, no heap, no RTOS. */
#ifndef SCHED_H
#define SCHED_H

#include "hal/hal_types.h"

#define SCHED_MAX_TASKS 8U

typedef void (*sched_run_fn)(void);

typedef struct
{
    hal_u32 period_ms;
    hal_u32 offset_ms;
    sched_run_fn run;
} sched_task;

/* Rejects NULL table, count 0 or > SCHED_MAX_TASKS, period 0,
 * offset >= period and NULL run functions with HAL_ERR_ARG. */
hal_status sched_init(const sched_task *tasks, hal_u8 count, hal_u32 now_ms);

/* Runs every due task once, in table order. Wrap-around safe. */
void sched_poll(hal_u32 now_ms);

/* Number of times a task was a full period or more late (0 if index invalid). */
hal_u32 sched_overruns(hal_u8 index);

#endif /* SCHED_H */
