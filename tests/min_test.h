/* Unity-style C89 test harness: setUp/tearDown, RUN_TEST and typed assertions. */
#ifndef MIN_TEST_H
#define MIN_TEST_H

#include <stdio.h>
#include "hal/hal_types.h"

static int unity_tests_run = 0;
static int unity_tests_failed = 0;
static int unity_current_failed = 0;

void setUp(void);
void tearDown(void);

#define UNITY_BEGIN()                                                                    \
    do                                                                                   \
    {                                                                                    \
        unity_tests_run = 0;                                                             \
        unity_tests_failed = 0;                                                          \
        unity_current_failed = 0;                                                        \
    } while (0)

#define RUN_TEST(test_fn)                                                                \
    do                                                                                   \
    {                                                                                    \
        unity_current_failed = 0;                                                        \
        setUp();                                                                         \
        test_fn();                                                                       \
        tearDown();                                                                      \
        unity_tests_run++;                                                               \
        if (unity_current_failed != 0)                                                   \
        {                                                                                \
            unity_tests_failed++;                                                        \
        }                                                                                \
    } while (0)

#define UNITY_END()                                                                      \
    ((unity_tests_failed == 0)                                                           \
         ? 0                                                                             \
         : ((void)printf("%d Tests %d Failures\n", unity_tests_run, unity_tests_failed), \
            1))

#define TEST_ASSERT_TRUE(cond)                                                           \
    do                                                                                   \
    {                                                                                    \
        if (!(cond))                                                                     \
        {                                                                                \
            (void)printf("%s:%d: FAIL: Expected TRUE: %s\n",                             \
                         __FILE__, __LINE__, #cond);                                     \
            unity_current_failed = 1;                                                    \
            return;                                                                      \
        }                                                                                \
    } while (0)

#define TEST_ASSERT_FALSE(cond)                                                          \
    do                                                                                   \
    {                                                                                    \
        if (cond)                                                                        \
        {                                                                                \
            (void)printf("%s:%d: FAIL: Expected FALSE: %s\n",                            \
                         __FILE__, __LINE__, #cond);                                     \
            unity_current_failed = 1;                                                    \
            return;                                                                      \
        }                                                                                \
    } while (0)

#define TEST_ASSERT_EQUAL_INT32(expected, actual)                                        \
    do                                                                                   \
    {                                                                                    \
        hal_i32 expected_i32 = (expected);                                               \
        hal_i32 actual_i32 = (actual);                                                   \
        if (expected_i32 != actual_i32)                                                  \
        {                                                                                \
            (void)printf("%s:%d: FAIL: Expected %d Was %d\n",                            \
                         __FILE__, __LINE__, (int)expected_i32, (int)actual_i32);        \
            unity_current_failed = 1;                                                    \
            return;                                                                      \
        }                                                                                \
    } while (0)

#define TEST_ASSERT_EQUAL_UINT32(expected, actual)                                       \
    do                                                                                   \
    {                                                                                    \
        hal_u32 expected_u32 = (expected);                                               \
        hal_u32 actual_u32 = (actual);                                                   \
        if (expected_u32 != actual_u32)                                                  \
        {                                                                                \
            (void)printf("%s:%d: FAIL: Expected %uU Was %uU\n",                          \
                         __FILE__, __LINE__, (unsigned int)expected_u32,                 \
                         (unsigned int)actual_u32);                                      \
            unity_current_failed = 1;                                                    \
            return;                                                                      \
        }                                                                                \
    } while (0)

#define TEST_ASSERT_EQUAL_UINT8(expected, actual)                                        \
    do                                                                                   \
    {                                                                                    \
        hal_u8 expected_u8 = (expected);                                                 \
        hal_u8 actual_u8 = (actual);                                                     \
        if (expected_u8 != actual_u8)                                                    \
        {                                                                                \
            (void)printf("%s:%d: FAIL: Expected %uU Was %uU\n",                          \
                         __FILE__, __LINE__, (unsigned int)expected_u8,                  \
                         (unsigned int)actual_u8);                                       \
            unity_current_failed = 1;                                                    \
            return;                                                                      \
        }                                                                                \
    } while (0)

#define TEST_ASSERT_EQUAL_STATUS(expected, actual)                                       \
    do                                                                                   \
    {                                                                                    \
        hal_status expected_status = (expected);                                         \
        hal_status actual_status = (actual);                                             \
        if (expected_status != actual_status)                                            \
        {                                                                                \
            (void)printf("%s:%d: FAIL: Expected status %d Was %d\n",                     \
                         __FILE__, __LINE__, (int)expected_status, (int)actual_status);  \
            unity_current_failed = 1;                                                    \
            return;                                                                      \
        }                                                                                \
    } while (0)

#endif /* MIN_TEST_H */
