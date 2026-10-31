/* CRC-16-CCITT (polynomial 0x1021, seed 0xFFFF) integrity calculation. */
#ifndef CRC16_H
#define CRC16_H

#include "hal/hal_types.h"

#define CRC16_CCITT_INIT 0xFFFFU

hal_u32 crc16_ccitt_byte(hal_u32 crc, hal_u8 byte_in);
hal_u32 crc16_ccitt_words(const hal_i32 *words, hal_u8 count);

#endif /* CRC16_H */
