#include "min_test.h"
#include "support/crc16.h"

void setUp(void)
{
}

void tearDown(void)
{
}

/* @trace("REQ-CRC16") */
static void test_crc16_good_cases(void)
{
    /* Standard ASCII "123456789" CRC-16-CCITT (0xFFFF seed, 0x1021 poly) = 0x29B1. */
    static const hal_u8 ascii_digits[9] = {0x31U, 0x32U, 0x33U, 0x34U, 0x35U,
                                           0x36U, 0x37U, 0x38U, 0x39U};
    static const hal_i32 words_a[2] = {100, -200};
    static const hal_i32 words_b[2] = {100, -201};
    hal_u8 index;
    hal_u32 crc = CRC16_CCITT_INIT;

    for (index = 0U; index < 9U; index++)
    {
        crc = crc16_ccitt_byte(crc, ascii_digits[index]);
    }
    TEST_ASSERT_EQUAL_UINT32(0x29B1U, crc);
    TEST_ASSERT_TRUE(crc16_ccitt_words(words_a, 2U) != crc16_ccitt_words(words_b, 2U));
}

/* @trace("REQ-CRC16") */
static void test_crc16_edge_cases(void)
{
    static const hal_i32 zero_word[1] = {0};

    /* Zero count returns seed CRC16_CCITT_INIT. */
    TEST_ASSERT_EQUAL_UINT32(CRC16_CCITT_INIT, crc16_ccitt_words(zero_word, 0U));
    /* Upper bits above 16-bit seed are masked out cleanly. */
    TEST_ASSERT_EQUAL_UINT32(crc16_ccitt_byte(0xFFFFU, 0xA5U),
                             crc16_ccitt_byte(0x1234FFFFU, 0xA5U));
}

/* @trace("REQ-CRC16") */
static void test_crc16_worst_cases(void)
{
    static const hal_i32 extreme_words[4] = {HAL_I32_MIN, -1, 0, HAL_I32_MAX};
    hal_u32 first_pass = crc16_ccitt_words(extreme_words, 4U);
    hal_u32 second_pass = crc16_ccitt_words(extreme_words, 4U);

    TEST_ASSERT_EQUAL_UINT32(first_pass, second_pass);
    TEST_ASSERT_TRUE(first_pass <= 0xFFFFU);
}

/* @trace("REQ-CRC16") */
static void test_crc16_failure_cases(void)
{
    /* NULL word pointer safely returns CRC16_CCITT_INIT without dereferencing. */
    TEST_ASSERT_EQUAL_UINT32(CRC16_CCITT_INIT, crc16_ccitt_words(HAL_NULL, 4U));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_crc16_good_cases);
    RUN_TEST(test_crc16_edge_cases);
    RUN_TEST(test_crc16_worst_cases);
    RUN_TEST(test_crc16_failure_cases);
    return UNITY_END();
}
