#include "support/regulator.h"
#include "support/dsp_math.h"

hal_status pid_init(pid_controller *pid, const pid_config *config)
{
    hal_status status = HAL_ERR_ARG;
    if (pid != HAL_NULL)
    {
        pid->configured = HAL_FALSE;
        if ((config != HAL_NULL) && (config->kp_q8 >= 0) && (config->ki_q8 >= 0) &&
            (config->kd_q8 >= 0) && (config->low_limit <= config->high_limit))
        {
            pid->config = *config;
            (void)dsp_clamp(0, config->low_limit, config->high_limit, &pid->integral);
            pid->prev_measurement = 0;
            pid->has_prev = HAL_FALSE;
            pid->configured = HAL_TRUE;
            status = HAL_OK;
        }
    }
    return status;
}

hal_status pid_reset(pid_controller *pid)
{
    hal_status status = HAL_ERR_ARG;
    if ((pid != HAL_NULL) && (pid->configured == HAL_TRUE))
    {
        (void)dsp_clamp(0, pid->config.low_limit, pid->config.high_limit, &pid->integral);
        pid->prev_measurement = 0;
        pid->has_prev = HAL_FALSE;
        status = HAL_OK;
    }
    return status;
}

hal_status pid_step(
    pid_controller *pid,
    hal_i32 setpoint,
    hal_i32 measurement,
    hal_i32 *control_out)
{
    hal_status status = HAL_ERR_ARG;
    if ((pid != HAL_NULL) && (control_out != HAL_NULL) && (pid->configured == HAL_TRUE))
    {
        hal_i32 deviation = dsp_sat_sub(setpoint, measurement);
        hal_i32 p_term = (deviation * pid->config.kp_q8) / 256;
        hal_i32 i_step = (deviation * pid->config.ki_q8) / 256;
        hal_i32 next_i = dsp_sat_add(pid->integral, i_step);
        hal_i32 d_term = 0;
        hal_i32 raw_sum;
        (void)dsp_clamp(next_i, pid->config.low_limit, pid->config.high_limit, &pid->integral);
        if (pid->has_prev == HAL_TRUE)
        {
            hal_i32 delta_meas = dsp_sat_sub(measurement, pid->prev_measurement);
            d_term = -((delta_meas * pid->config.kd_q8) / 256);
        }
        pid->prev_measurement = measurement;
        pid->has_prev = HAL_TRUE;
        raw_sum = dsp_sat_add(dsp_sat_add(p_term, pid->integral), d_term);
        status = dsp_clamp(raw_sum, pid->config.low_limit, pid->config.high_limit, control_out);
    }
    return status;
}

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
