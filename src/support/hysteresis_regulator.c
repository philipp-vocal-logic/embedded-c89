#include "support/hysteresis_regulator.h"

hal_status hysteresis_init(
    hysteresis_regulator *regulator,
    hal_i32 low_edge,
    hal_i32 high_edge,
    hal_bool initial_active)
{
    hal_status status = HAL_ERR_ARG;
    if (regulator != HAL_NULL)
    {
        regulator->configured = HAL_FALSE;
        if (low_edge <= high_edge)
        {
            regulator->low_edge = low_edge;
            regulator->high_edge = high_edge;
            regulator->active = (initial_active != HAL_FALSE) ? HAL_TRUE : HAL_FALSE;
            regulator->configured = HAL_TRUE;
            status = HAL_OK;
        }
    }
    return status;
}

hal_status hysteresis_step(
    hysteresis_regulator *regulator,
    hal_i32 measurement,
    hal_bool *active_out)
{
    hal_status status = HAL_ERR_ARG;
    if ((regulator != HAL_NULL) && (active_out != HAL_NULL) &&
        (regulator->configured == HAL_TRUE))
    {
        if (measurement >= regulator->high_edge)
        {
            regulator->active = HAL_TRUE;
        }
        else if (measurement <= regulator->low_edge)
        {
            regulator->active = HAL_FALSE;
        }
        else
        {
            /* Within dead-zone: retain current output state. */
        }
        *active_out = regulator->active;
        status = HAL_OK;
    }
    return status;
}
