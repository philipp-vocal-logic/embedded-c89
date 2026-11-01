#include "support/pid_regulator.h"
#include "support/dsp_math.h"

static hal_i32 compute_integral_step(hal_i32 deviation, const pid_config *config)
{
    hal_u32 whole_seconds_u32 = config->dt_ms / HAL_MS_PER_SECOND;
    hal_u32 remainder_ms_u32 = config->dt_ms % HAL_MS_PER_SECOND;
    hal_i32 rate_i = dsp_saturating_multiply_q8(deviation, config->ki_q8);
    hal_i32 whole_seconds = (hal_i32)whole_seconds_u32;
    hal_i32 remainder_ms = (hal_i32)remainder_ms_u32;
    hal_i32 whole_delta = dsp_saturating_multiply(rate_i, whole_seconds);
    hal_i32 remainder_delta =
        dsp_saturating_multiply(rate_i, remainder_ms) / (hal_i32)HAL_MS_PER_SECOND;
    return dsp_saturating_add(whole_delta, remainder_delta);
}

hal_status pid_init(pid_controller *pid, const pid_config *config)
{
    hal_status status = HAL_ERR_ARG;
    if (pid != HAL_NULL)
    {
        pid->configured = HAL_FALSE;
        if ((config != HAL_NULL) && (config->kp_q8 >= 0) && (config->ki_q8 >= 0) &&
            (config->kd_q8 >= 0) && (config->dt_ms > 0U) &&
            (config->low_limit <= config->high_limit))
        {
            pid->config = *config;
            (void)dsp_clamp(0, config->low_limit, config->high_limit, &pid->integral);
            pid->previous_measurement = 0;
            pid->has_previous = HAL_FALSE;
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
        pid->previous_measurement = 0;
        pid->has_previous = HAL_FALSE;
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
        hal_i32 deviation = dsp_saturating_subtract(setpoint, measurement);
        hal_i32 p_term = dsp_saturating_multiply_q8(deviation, pid->config.kp_q8);
        hal_i32 i_step = compute_integral_step(deviation, &pid->config);
        hal_i32 next_i = dsp_saturating_add(pid->integral, i_step);
        hal_i32 d_term = 0;
        hal_i32 raw_sum;
        (void)dsp_clamp(next_i, pid->config.low_limit, pid->config.high_limit, &pid->integral);
        if (pid->has_previous == HAL_TRUE)
        {
            hal_i32 negative_delta =
                dsp_saturating_subtract(pid->previous_measurement, measurement);
            hal_i32 scaled_kd = dsp_saturating_multiply_q8(negative_delta, pid->config.kd_q8);
            hal_i32 kd_ms = dsp_saturating_multiply(scaled_kd, (hal_i32)HAL_MS_PER_SECOND);
            d_term = kd_ms / (hal_i32)pid->config.dt_ms;
        }
        pid->previous_measurement = measurement;
        pid->has_previous = HAL_TRUE;
        raw_sum = dsp_saturating_add(dsp_saturating_add(p_term, pid->integral), d_term);
        status = dsp_clamp(raw_sum, pid->config.low_limit, pid->config.high_limit, control_out);
    }
    return status;
}
