/* Minimal C89 test harness: MT_CHECK records failures, MT_EXIT returns 0/1. */
#ifndef MIN_TEST_H
#define MIN_TEST_H

#include <stdio.h>

static int mt_failures = 0;

#define MT_CHECK(cond)                                                                   \
    do                                                                                   \
    {                                                                                    \
        if (!(cond))                                                                     \
        {                                                                                \
            (void)printf("%s:%d: check failed: %s\n", __FILE__, __LINE__, #cond);        \
            mt_failures++;                                                               \
        }                                                                                \
    } while (0)

#define MT_EXIT() ((mt_failures == 0) ? 0 : 1)

#endif /* MIN_TEST_H */
