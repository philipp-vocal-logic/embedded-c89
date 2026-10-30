/* Physical GPIO interface; bound at link time to port/host or port/rp2040. */
#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include "hal/hal_types.h"

/* RP2040 user bank 0 exposes GP0..GP29. */
#define HAL_GPIO_PIN_COUNT 30U

typedef enum
{
    HAL_DIR_IN = 0,
    HAL_DIR_OUT = 1
} hal_dir;

typedef enum
{
    HAL_PULL_NONE = 0,
    HAL_PULL_UP = 1,
    HAL_PULL_DOWN = 2
} hal_pull;

hal_status hal_gpio_configure(hal_u8 pin, hal_dir dir, hal_pull pull);
hal_status hal_gpio_write(hal_u8 pin, hal_bool high);
hal_status hal_gpio_read(hal_u8 pin, hal_bool *high);

#endif /* HAL_GPIO_H */
