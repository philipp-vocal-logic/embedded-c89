/* Target entry: wire the board, bind the application, run the scheduler. */
#include "app/app.h"
#include "hal/hal_tick.h"
#include "sched/sched.h"
#include "wiring/wiring.h"

static hal_bool start(void)
{
    hal_bool started = HAL_FALSE;
    hal_tick_init();
    if ((wiring_init() == HAL_OK) && (app_heartbeat_init(&WIRING_LED_STATUS) == HAL_OK) &&
        (app_button_init(&WIRING_BUTTON_USER, &WIRING_LED_USER) == HAL_OK) &&
        (sched_init(WIRING_TASKS, WIRING_TASK_COUNT, hal_tick_now_ms()) == HAL_OK))
    {
        started = HAL_TRUE;
    }
    return started;
}

int main(void)
{
    hal_bool started = start();
    for (;;)
    {
        if (started == HAL_TRUE)
        {
            sched_poll(hal_tick_now_ms());
        }
    }
}
