/* RP2350 PICOBIN IMAGE_DEF block in the first 4 KiB of flash (datasheet 5.9.5).
 *
 * The bootrom scans the first 4 KiB of flash for a PICOBIN block loop bounded by
 * 0xFFFFDED3 and 0xAB123579; word 1 declares a Secure ARM executable for RP2350,
 * word 2 is the end-of-items marker with total item size 1 word, and word 3 is
 * a zero relative offset linking this single block to itself. */
#include "hal/hal_types.h"

#define RP2350_IMAGE_BLOCK_WORDS 5

static const hal_u32 rp2350_image_block[RP2350_IMAGE_BLOCK_WORDS]
    __attribute__((section(".image_block"), used)) = {
        0xFFFFDED3U, 0x10210142U, 0x000001FFU, 0x00000000U, 0xAB123579U};
