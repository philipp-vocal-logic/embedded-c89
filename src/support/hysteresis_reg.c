#include "support/hysteresis_reg.h"

hal_status hysteresis_init(
    hysteresis_reg *reg,
    hal_i32 low_edge,
    hal_i32 high_edge,
    hal_bool initial_active)
{
    hal_status status = HAL_ERR_ARG;
    if (reg != HAL_NULL)
    {
        reg->configured = HAL_FALSE;
        if (low_edge <= high_edge)
        {
            reg->low_edge = low_edge;
            reg->high_edge = high_edge;
            reg->active = (initial_active != HAL_FALSE) ? HAL_TRUE : HAL_FALSE;
            reg->configured = HAL_TRUE;
            status = HAL_OK;
        }
    }
    return status;
}

hal_status hysteresis_step(
    hysteresis_reg *reg,
    hal_i32 measurement,
    hal_bool *active_out)
{
    hal_status status = HAL_ERR_ARG;
    if ((reg != HAL_NULL) && (active_out != HAL_NULL) && (reg->configured == HAL_TRUE))
    {
        if (measurement >= reg->high_edge)
        {
            reg->active = HAL_TRUE;
        }
        else if (measurement <= reg->low_edge)
        {
            reg->active = HAL_FALSE;
        }
        else
        {
            /* Within dead-zone: retain current output state. */
        }
        *active_out = reg->active;
        status = HAL_OK;
    }
    return status;
}
