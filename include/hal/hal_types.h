/* Fixed-width types and scaled SI time constants for C89, checked at compile time. */
#ifndef HAL_TYPES_H
#define HAL_TYPES_H

typedef unsigned char hal_u8;
typedef unsigned int hal_u32;
typedef signed int hal_i32;
typedef unsigned char hal_bool;

#define HAL_FALSE ((hal_bool)0U)
#define HAL_TRUE ((hal_bool)1U)
#define HAL_NULL ((void *)0)

#define HAL_I32_MAX ((hal_i32)0x7FFFFFFF)
#define HAL_I32_MIN ((hal_i32)(-HAL_I32_MAX - 1))

/* Unified scaled SI time base: milliseconds (ms) per second and microseconds (us) per ms. */
#define HAL_MS_PER_SECOND 1000U
#define HAL_US_PER_MS 1000U
#define HAL_DLT_TICKS_PER_MS 10U
#define HAL_Q8_ONE 256

/* Compile-time size checks: a negative array size breaks the build. */
typedef char hal_check_u8[(sizeof(hal_u8) == 1U) ? 1 : -1];
typedef char hal_check_u32[(sizeof(hal_u32) == 4U) ? 1 : -1];
typedef char hal_check_i32[(sizeof(hal_i32) == 4U) ? 1 : -1];

typedef enum
{
    HAL_OK = 0,
    HAL_ERR_ARG = 1,
    HAL_ERR_PIN = 2,
    HAL_ERR_FULL = 3,
    HAL_ERR_EMPTY = 4,
    HAL_ERR_RANGE = 5,
    HAL_ERR_CRC = 6
} hal_status;

/* Interface-independent HAL byte output sink (UART stream, SRAM ringbuffer, inet endpoint). */
typedef hal_status (*hal_output_fn)(const hal_u8 *octets, hal_u8 length);

#endif /* HAL_TYPES_H */
