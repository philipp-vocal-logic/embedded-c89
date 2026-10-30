#include "hal/hal_signal.h"
#include "min_test.h"
#include "port/fake_port.h"

static const hal_signal led_high = {3U, HAL_DIR_OUT, HAL_PULL_NONE, HAL_TRUE};
static const hal_signal led_low = {4U, HAL_DIR_OUT, HAL_PULL_NONE, HAL_FALSE};
static const hal_signal button_low = {5U, HAL_DIR_IN, HAL_PULL_UP, HAL_FALSE};
static const hal_signal bad_pin = {HAL_GPIO_PIN_COUNT, HAL_DIR_OUT, HAL_PULL_NONE, HAL_TRUE};

/* @trace("REQ-HAL") */
static void test_set_drives_active_level(void)
{
    fake_port_reset();
    MT_CHECK(hal_signal_configure(&led_high) == HAL_OK);
    MT_CHECK(hal_signal_configure(&led_low) == HAL_OK);
    MT_CHECK(hal_signal_set(&led_high, HAL_TRUE) == HAL_OK);
    MT_CHECK(hal_signal_set(&led_low, HAL_TRUE) == HAL_OK);
    MT_CHECK(fake_port_output(3U) == HAL_TRUE);
    MT_CHECK(fake_port_output(4U) == HAL_FALSE); /* active low */
}

/* @trace("REQ-HAL") */
static void test_get_inverts_active_low_input(void)
{
    hal_bool active = HAL_TRUE;
    fake_port_reset();
    MT_CHECK(hal_signal_configure(&button_low) == HAL_OK);
    MT_CHECK(fake_port_pull(5U) == HAL_PULL_UP);
    fake_port_set_input(5U, HAL_TRUE);
    MT_CHECK(hal_signal_get(&button_low, &active) == HAL_OK);
    MT_CHECK(active == HAL_FALSE);
    fake_port_set_input(5U, HAL_FALSE);
    MT_CHECK(hal_signal_get(&button_low, &active) == HAL_OK);
    MT_CHECK(active == HAL_TRUE);
}

/* @trace("REQ-HAL") */
static void test_all_pins_roundtrip(void)
{
    hal_u8 pin;
    hal_bool high = HAL_FALSE;
    fake_port_reset();
    for (pin = 0U; pin < HAL_GPIO_PIN_COUNT; pin++)
    {
        MT_CHECK(hal_gpio_configure(pin, HAL_DIR_OUT, HAL_PULL_NONE) == HAL_OK);
        MT_CHECK(hal_gpio_write(pin, HAL_TRUE) == HAL_OK);
        MT_CHECK(hal_gpio_read(pin, &high) == HAL_OK);
        MT_CHECK(high == HAL_TRUE);
    }
}

/* @trace("REQ-HAL") */
static void test_rejects_invalid_use(void)
{
    hal_bool active = HAL_TRUE;
    fake_port_reset();
    MT_CHECK(hal_signal_configure(&bad_pin) == HAL_ERR_PIN);
    MT_CHECK(hal_signal_set(&bad_pin, HAL_TRUE) == HAL_ERR_PIN);
    MT_CHECK(hal_signal_configure(0) == HAL_ERR_ARG);
    MT_CHECK(hal_signal_set(0, HAL_TRUE) == HAL_ERR_ARG);
    MT_CHECK(hal_signal_get(&button_low, 0) == HAL_ERR_ARG);
    MT_CHECK(hal_signal_set(&button_low, HAL_TRUE) == HAL_ERR_ARG); /* input */
    MT_CHECK(hal_signal_set(&led_high, HAL_TRUE) == HAL_ERR_PIN);   /* unconfigured */
    MT_CHECK(hal_signal_get(&button_low, &active) == HAL_ERR_PIN);  /* unconfigured */
    MT_CHECK(active == HAL_TRUE);                                   /* untouched */
}

/* @trace("REQ-HAL") */
static void test_faulty_pin_reports_error(void)
{
    fake_port_reset();
    MT_CHECK(hal_signal_configure(&led_high) == HAL_OK);
    fake_port_set_fault(3U, HAL_TRUE);
    MT_CHECK(hal_signal_set(&led_high, HAL_TRUE) == HAL_ERR_PIN);
    MT_CHECK(fake_port_output(3U) == HAL_FALSE);
}

int main(void)
{
    test_set_drives_active_level();
    test_get_inverts_active_low_input();
    test_all_pins_roundtrip();
    test_rejects_invalid_use();
    test_faulty_pin_reports_error();
    return MT_EXIT();
}
