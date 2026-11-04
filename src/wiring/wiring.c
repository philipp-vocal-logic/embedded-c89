#include "wiring/wiring.h"

/* The generated task table must fit the static scheduler. */
typedef char wiring_check_tasks[(WIRING_TASK_COUNT <= SCHEDULER_MAX_TASKS) ? 1 : -1];

hal_status wiring_init(void)
{
    hal_u8 index;
    hal_status status = HAL_OK;
    for (index = 0U; (status == HAL_OK) && (index < WIRING_SIGNAL_COUNT); index++)
    {
        status = hal_signal_configure(WIRING_SIGNALS[index]);
    }
    return status;
}
