#include "app/app.h"
#include "min_test.h"
#include "port/fake_port.h"

#define LED_PIN 1U
#define BTN_PIN 2U
#define USER_PIN 3U

static const hal_signal led = {LED_PIN, HAL_DIR_OUT, HAL_PULL_NONE, HAL_TRUE};
static const hal_signal button = {BTN_PIN, HAL_DIR_IN, HAL_PULL_UP, HAL_FALSE};
static const hal_signal user_led = {USER_PIN, HAL_DIR_OUT, HAL_PULL_NONE, HAL_TRUE};

static void setup(void)
{
    fake_port_reset();
    (void)hal_signal_configure(&led);
    (void)hal_signal_configure(&button);
    (void)hal_signal_configure(&user_led);
    fake_port_set_input(BTN_PIN, HAL_TRUE); /* released (active low) */
}

static void sample_button(hal_bool pressed, hal_u8 count)
{
    hal_u8 index;
    fake_port_set_input(BTN_PIN, (pressed == HAL_TRUE) ? HAL_FALSE : HAL_TRUE);
    for (index = 0U; index < count; index++)
    {
        app_button_run();
    }
}

/* @trace("REQ-HEARTBEAT") */
static void test_heartbeat_toggles_each_run(void)
{
    setup();
    MT_CHECK(app_heartbeat_init(&led) == HAL_OK);
    MT_CHECK(fake_port_output(LED_PIN) == HAL_FALSE);
    app_heartbeat_run();
    MT_CHECK(fake_port_output(LED_PIN) == HAL_TRUE);
    app_heartbeat_run();
    MT_CHECK(fake_port_output(LED_PIN) == HAL_FALSE);
    MT_CHECK(app_heartbeat_errors() == 0U);
}

/* @trace("REQ-HEARTBEAT") */
static void test_heartbeat_counts_write_faults(void)
{
    setup();
    MT_CHECK(app_heartbeat_init(&led) == HAL_OK);
    fake_port_set_fault(LED_PIN, HAL_TRUE);
    app_heartbeat_run();
    MT_CHECK(app_heartbeat_errors() == 1U);
    fake_port_set_fault(LED_PIN, HAL_FALSE);
    app_heartbeat_run(); /* recovers and toggles from the last good state */
    MT_CHECK(fake_port_output(LED_PIN) == HAL_TRUE);
    MT_CHECK(app_heartbeat_init(0) == HAL_ERR_ARG);
    app_heartbeat_run();
    MT_CHECK(app_heartbeat_errors() == 1U);
}

/* @trace("REQ-DEBOUNCE") */
static void test_button_press_after_stable_samples(void)
{
    setup();
    MT_CHECK(app_button_init(&button, &user_led) == HAL_OK);
    sample_button(HAL_TRUE, APP_DEBOUNCE_SAMPLES);
    MT_CHECK(fake_port_output(USER_PIN) == HAL_TRUE);
    sample_button(HAL_FALSE, APP_DEBOUNCE_SAMPLES);
    MT_CHECK(fake_port_output(USER_PIN) == HAL_FALSE);
    MT_CHECK(app_button_errors() == 0U);
}

/* @trace("REQ-DEBOUNCE") */
static void test_button_ignores_short_bounce(void)
{
    hal_u8 bounce;
    setup();
    MT_CHECK(app_button_init(&button, &user_led) == HAL_OK);
    sample_button(HAL_TRUE, (hal_u8)(APP_DEBOUNCE_SAMPLES - 1U));
    MT_CHECK(fake_port_output(USER_PIN) == HAL_FALSE);
    for (bounce = 0U; bounce < 10U; bounce++)
    {
        sample_button((hal_bool)(bounce & 1U), 1U);
    }
    MT_CHECK(fake_port_output(USER_PIN) == HAL_FALSE);
    sample_button(HAL_TRUE, 1U); /* completes N samples after the last bounce */
    sample_button(HAL_TRUE, 1U);
    MT_CHECK(fake_port_output(USER_PIN) == HAL_TRUE);
}

/* @trace("REQ-DEBOUNCE") */
static void test_button_read_fault_keeps_led(void)
{
    setup();
    MT_CHECK(app_button_init(&button, &user_led) == HAL_OK);
    sample_button(HAL_TRUE, (hal_u8)(APP_DEBOUNCE_SAMPLES - 1U));
    fake_port_set_fault(BTN_PIN, HAL_TRUE);
    app_button_run();
    MT_CHECK(app_button_errors() == 1U);
    fake_port_set_fault(BTN_PIN, HAL_FALSE);
    sample_button(HAL_TRUE, 1U); /* debounce restarted after the fault */
    MT_CHECK(fake_port_output(USER_PIN) == HAL_FALSE);
    sample_button(HAL_TRUE, (hal_u8)(APP_DEBOUNCE_SAMPLES - 1U));
    MT_CHECK(fake_port_output(USER_PIN) == HAL_TRUE);
}

/* @trace("REQ-DEBOUNCE") */
static void test_button_rejects_missing_signals(void)
{
    setup();
    MT_CHECK(app_button_init(0, &user_led) == HAL_ERR_ARG);
    MT_CHECK(app_button_init(&button, 0) == HAL_ERR_ARG);
    MT_CHECK(app_button_init(&button, &button) == HAL_ERR_ARG); /* LED must be output */
    app_button_run();
    MT_CHECK(app_button_errors() == 1U);
}

int main(void)
{
    test_heartbeat_toggles_each_run();
    test_heartbeat_counts_write_faults();
    test_button_press_after_stable_samples();
    test_button_ignores_short_bounce();
    test_button_read_fault_keeps_led();
    test_button_rejects_missing_signals();
    return MT_EXIT();
}
