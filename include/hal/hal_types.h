/* Fixed-width types for C89 (no <stdint.h>), checked at compile time. */
#ifndef HAL_TYPES_H
#define HAL_TYPES_H

typedef unsigned char hal_u8;
typedef unsigned int hal_u32;
typedef unsigned char hal_bool;

#define HAL_FALSE ((hal_bool)0U)
#define HAL_TRUE ((hal_bool)1U)
#define HAL_NULL ((void *)0)

/* Compile-time size checks: a negative array size breaks the build. */
typedef char hal_check_u8[(sizeof(hal_u8) == 1U) ? 1 : -1];
typedef char hal_check_u32[(sizeof(hal_u32) == 4U) ? 1 : -1];

typedef enum
{
    HAL_OK = 0,
    HAL_ERR_ARG = 1,
    HAL_ERR_PIN = 2
} hal_status;

#endif /* HAL_TYPES_H */
