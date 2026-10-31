#include "support/crc16.h"

hal_u32 crc16_ccitt_byte(hal_u32 crc, hal_u8 byte_in)
{
    hal_u8 bit;
    hal_u32 next_crc = (crc & 0xFFFFU) ^ ((hal_u32)byte_in << 8U);
    for (bit = 0U; bit < 8U; bit++)
    {
        hal_u32 shifted = (next_crc << 1U) & 0xFFFFU;
        next_crc = ((next_crc & 0x8000U) != 0U) ? (shifted ^ 0x1021U) : shifted;
    }
    return next_crc;
}

hal_u32 crc16_ccitt_words(const hal_i32 *words, hal_u8 count)
{
    hal_u32 crc = CRC16_CCITT_INIT;
    if (words != HAL_NULL)
    {
        hal_u8 index;
        for (index = 0U; index < count; index++)
        {
            hal_u32 word = (hal_u32)words[index];
            crc = crc16_ccitt_byte(crc, (hal_u8)(word & 0xFFU));
            crc = crc16_ccitt_byte(crc, (hal_u8)((word >> 8U) & 0xFFU));
            crc = crc16_ccitt_byte(crc, (hal_u8)((word >> 16U) & 0xFFU));
            crc = crc16_ccitt_byte(crc, (hal_u8)((word >> 24U) & 0xFFU));
        }
    }
    return crc;
}
