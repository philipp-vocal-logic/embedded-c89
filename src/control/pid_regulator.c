#include "control/pid_regulator.h"
#include "support/dsp_math.h"

static hal_i32 divide_by_dt(hal_i32 numerator, hal_u32 dt_ms)
{
    hal_u32 raw = (hal_u32)numerator;
    hal_u32 magnitude = (numerator < 0) ? (0U - raw) : raw;
    hal_u32 quotient = magnitude / dt_ms;
    hal_u32 clamped = (quotient > 0x7FFFFFFFU) ? 0x7FFFFFFFU : quotient;
    hal_i32 positive_quotient = (hal_i32)clamped;
    hal_i32 negative_quotient = (quotient >= 0x80000000U) ? HAL_I32_MIN : -positive_quotient;
    return (numerator < 0) ? negative_quotient : positive_quotient;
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
            hal_i32 effective_ki = (config->ki_q8 > 0) ? config->ki_q8 : 1;
            pid->config = *config;
            (void)integrator_init(
                &pid->integrator,
                effective_ki,
                config->dt_ms,
                config->low_limit,
                config->high_limit);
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
        (void)integrator_reset(&pid->integrator, 0);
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
        hal_i32 rate_input = (pid->config.ki_q8 > 0) ? deviation : 0;
        hal_i32 i_term = 0;
        hal_i32 d_term = 0;
        hal_i32 raw_sum;
        (void)integrator_step(&pid->integrator, rate_input, &i_term);
        if (pid->has_previous == HAL_TRUE)
        {
            hal_i32 negative_delta =
                dsp_saturating_subtract(pid->previous_measurement, measurement);
            hal_i32 scaled_kd = dsp_saturating_multiply_q8(negative_delta, pid->config.kd_q8);
            hal_i32 kd_ms = dsp_saturating_multiply(scaled_kd, (hal_i32)HAL_MS_PER_SECOND);
            d_term = divide_by_dt(kd_ms, pid->config.dt_ms);
        }
        pid->previous_measurement = measurement;
        pid->has_previous = HAL_TRUE;
        raw_sum = dsp_saturating_add(dsp_saturating_add(p_term, i_term), d_term);
        status = dsp_clamp(raw_sum, pid->config.low_limit, pid->config.high_limit, control_out);
    }
    return status;
}
