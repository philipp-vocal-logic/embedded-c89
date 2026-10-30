#include "min_test.h"
#include "support/integrator.h"
#include "support/param_store.h"
#include "support/regulator.h"
#include "support/signal_filter.h"

/* @trace("REQ-FILTER") */
static void test_ema_and_moving_avg(void)
{
    ema_filter ema;
    moving_avg avg;
    hal_i32 out = 0;

    MT_CHECK(ema_filter_init(HAL_NULL, 64U) == HAL_ERR_ARG);
    MT_CHECK(ema_filter_init(&ema, 0U) == HAL_ERR_ARG);
    MT_CHECK(ema_filter_init(&ema, 257U) == HAL_ERR_ARG);
    MT_CHECK(ema_filter_step(&ema, 100, &out) == HAL_ERR_ARG);

    MT_CHECK(ema_filter_init(&ema, 64U) == HAL_OK);
    MT_CHECK(ema_filter_step(&ema, 100, &out) == HAL_OK);
    MT_CHECK(out == 100);
    MT_CHECK(ema_filter_step(&ema, 200, &out) == HAL_OK);
    MT_CHECK(out == 125);
    MT_CHECK(ema_filter_reset(&ema) == HAL_OK);
    MT_CHECK(ema_filter_step(&ema, 400, &out) == HAL_OK);
    MT_CHECK(out == 400);
    MT_CHECK(ema_filter_step(&ema, 400, HAL_NULL) == HAL_ERR_ARG);

    MT_CHECK(moving_avg_init(HAL_NULL, 3U) == HAL_ERR_ARG);
    MT_CHECK(moving_avg_init(&avg, 0U) == HAL_ERR_ARG);
    MT_CHECK(moving_avg_init(&avg, (hal_u8)(MOVING_AVG_MAX_WIN + 1U)) == HAL_ERR_ARG);
    MT_CHECK(moving_avg_step(&avg, 10, &out) == HAL_ERR_ARG);

    MT_CHECK(moving_avg_init(&avg, 3U) == HAL_OK);
    MT_CHECK(moving_avg_step(&avg, 30, &out) == HAL_OK);
    MT_CHECK(out == 30);
    MT_CHECK(moving_avg_step(&avg, 60, &out) == HAL_OK);
    MT_CHECK(out == 45);
    MT_CHECK(moving_avg_step(&avg, 90, &out) == HAL_OK);
    MT_CHECK(out == 60);
    MT_CHECK(moving_avg_step(&avg, 120, &out) == HAL_OK);
    MT_CHECK(out == 90);
    MT_CHECK(moving_avg_reset(&avg) == HAL_OK);
    MT_CHECK(moving_avg_step(&avg, 15, &out) == HAL_OK);
    MT_CHECK(out == 15);
}

/* @trace("REQ-FILTER") */
static void test_median3_spike_rejection(void)
{
    median3_filter med;
    hal_i32 out = 0;

    MT_CHECK(median3_init(HAL_NULL) == HAL_ERR_ARG);
    MT_CHECK(median3_init(&med) == HAL_OK);
    MT_CHECK(median3_step(&med, 50, HAL_NULL) == HAL_ERR_ARG);

    MT_CHECK(median3_step(&med, 100, &out) == HAL_OK);
    MT_CHECK(out == 100);
    MT_CHECK(median3_step(&med, 100, &out) == HAL_OK);
    MT_CHECK(out == 100);
    /* Single-sample spike to 5000 is rejected once next normal sample arrives. */
    MT_CHECK(median3_step(&med, 5000, &out) == HAL_OK);
    MT_CHECK(out == 100);
    MT_CHECK(median3_step(&med, 102, &out) == HAL_OK);
    MT_CHECK(out == 102);
}

/* @trace("REQ-INTEGRATOR") */
static void test_integrator_accumulation_and_anti_windup(void)
{
    integrator_state integ;
    hal_i32 out = 0;

    MT_CHECK(integrator_init(HAL_NULL, 256, 10U, -100, 100) == HAL_ERR_ARG);
    MT_CHECK(integrator_init(&integ, 0, 10U, -100, 100) == HAL_ERR_ARG);
    MT_CHECK(integrator_init(&integ, 256, 0U, -100, 100) == HAL_ERR_ARG);
    MT_CHECK(integrator_init(&integ, 256, 10U, 50, -50) == HAL_ERR_ARG);
    MT_CHECK(integrator_step(&integ, 5, &out) == HAL_ERR_ARG);

    MT_CHECK(integrator_init(&integ, 256, 10U, -100, 100) == HAL_OK);
    MT_CHECK(integrator_step(&integ, 4, &out) == HAL_OK);
    MT_CHECK(out == 40);
    MT_CHECK(integrator_step(&integ, 8, &out) == HAL_OK);
    MT_CHECK(out == 100); /* Clamped at high_limit */
    /* Anti-windup: immediate reversal steps down from 100, not 120. */
    MT_CHECK(integrator_step(&integ, -3, &out) == HAL_OK);
    MT_CHECK(out == 70);

    MT_CHECK(integrator_reset(&integ, 500) == HAL_OK);
    MT_CHECK(integrator_step(&integ, 0, &out) == HAL_OK);
    MT_CHECK(out == 100);
}

/* @trace("REQ-PARAM") */
static void test_param_store_validation_and_crc(void)
{
    static const param_spec valid_specs[2] = {{1U, -50, 50, 0}, {2U, 10, 100, 25}};
    static const param_spec dup_specs[2] = {{1U, 0, 10, 5}, {1U, 0, 10, 5}};
    static const param_spec bad_def[1] = {{1U, 0, 10, 20}};
    param_store store;
    hal_i32 setting = 0;

    MT_CHECK(param_store_init(HAL_NULL, valid_specs, 2U) == HAL_ERR_ARG);
    MT_CHECK(param_store_init(&store, HAL_NULL, 2U) == HAL_ERR_ARG);
    MT_CHECK(param_store_init(&store, valid_specs, 0U) == HAL_ERR_ARG);
    MT_CHECK(param_store_init(&store, dup_specs, 2U) == HAL_ERR_ARG);
    MT_CHECK(param_store_init(&store, bad_def, 1U) == HAL_ERR_ARG);

    MT_CHECK(param_store_init(&store, valid_specs, 2U) == HAL_OK);
    MT_CHECK(param_store_verify(&store) == HAL_OK);
    MT_CHECK(param_store_get(&store, 2U, &setting) == HAL_OK);
    MT_CHECK(setting == 25);
    MT_CHECK(param_store_get(&store, 99U, &setting) == HAL_ERR_ARG);

    MT_CHECK(param_store_set(&store, 1U, -60) == HAL_ERR_RANGE);
    MT_CHECK(param_store_set(&store, 1U, 60) == HAL_ERR_RANGE);
    MT_CHECK(param_store_set(&store, 99U, 15) == HAL_ERR_ARG);
    MT_CHECK(param_store_set(&store, 1U, -20) == HAL_OK);
    MT_CHECK(param_store_get(&store, 1U, &setting) == HAL_OK);
    MT_CHECK(setting == -20);

    /* Simulate RAM bit-flip corruption in settings array. */
    store.settings[0] = 12;
    MT_CHECK(param_store_verify(&store) == HAL_ERR_CRC);
    MT_CHECK(param_store_get(&store, 1U, &setting) == HAL_ERR_CRC);
    MT_CHECK(param_store_set(&store, 1U, 5) == HAL_ERR_CRC);

    /* Reset restores defaults and recomputes valid CRC. */
    MT_CHECK(param_store_reset(&store) == HAL_OK);
    MT_CHECK(param_store_verify(&store) == HAL_OK);
    MT_CHECK(param_store_get(&store, 1U, &setting) == HAL_OK);
    MT_CHECK(setting == 0);
}

/* @trace("REQ-CONTROL") */
static void test_pid_and_hysteresis_regulator(void)
{
    static const pid_config cfg = {256, 128, 256, -100, 100};
    static const pid_config bad_cfg = {-1, 0, 0, -100, 100};
    pid_controller pid;
    hysteresis_reg hyst;
    hal_i32 control = 0;
    hal_bool active = HAL_FALSE;

    MT_CHECK(pid_init(HAL_NULL, &cfg) == HAL_ERR_ARG);
    MT_CHECK(pid_init(&pid, HAL_NULL) == HAL_ERR_ARG);
    MT_CHECK(pid_init(&pid, &bad_cfg) == HAL_ERR_ARG);
    MT_CHECK(pid_step(&pid, 10, 0, &control) == HAL_ERR_ARG);

    MT_CHECK(pid_init(&pid, &cfg) == HAL_OK);
    /* First step: setpoint jump from 0 to 40 causes no derivative kick (d_term = 0). */
    MT_CHECK(pid_step(&pid, 40, 0, &control) == HAL_OK);
    MT_CHECK(control == 60); /* P=40, I=20, D=0 */
    /* Measurement rises by 10: deviation=30, P=30, I=20+15=35, D=-10 -> 55. */
    MT_CHECK(pid_step(&pid, 40, 10, &control) == HAL_OK);
    MT_CHECK(control == 55);
    MT_CHECK(pid_reset(&pid) == HAL_OK);

    MT_CHECK(hysteresis_init(HAL_NULL, 20, 80, HAL_FALSE) == HAL_ERR_ARG);
    MT_CHECK(hysteresis_init(&hyst, 90, 80, HAL_FALSE) == HAL_ERR_ARG);
    MT_CHECK(hysteresis_init(&hyst, 20, 80, HAL_FALSE) == HAL_OK);
    MT_CHECK(hysteresis_step(&hyst, 50, &active) == HAL_OK);
    MT_CHECK(active == HAL_FALSE);
    MT_CHECK(hysteresis_step(&hyst, 80, &active) == HAL_OK);
    MT_CHECK(active == HAL_TRUE);
    MT_CHECK(hysteresis_step(&hyst, 50, &active) == HAL_OK);
    MT_CHECK(active == HAL_TRUE);
    MT_CHECK(hysteresis_step(&hyst, 20, &active) == HAL_OK);
    MT_CHECK(active == HAL_FALSE);
}

int main(void)
{
    test_ema_and_moving_avg();
    test_median3_spike_rejection();
    test_integrator_accumulation_and_anti_windup();
    test_param_store_validation_and_crc();
    test_pid_and_hysteresis_regulator();
    return MT_EXIT();
}
