/* RP2040 flash image layout. The bootrom copies the first 256 bytes of flash
 * (boot2, CRC32-checked) to SRAM and runs it; boot2 enables XIP and starts the
 * vector table at 0x10000100. */
MEMORY
{
    BOOT2 (rx)  : ORIGIN = 0x10000000, LENGTH = 256
    FLASH (rx)  : ORIGIN = 0x10000100, LENGTH = 2048K - 256
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 256K
}

ENTRY(rp2040_reset)

SECTIONS
{
    .boot2 :
    {
        KEEP(*(.boot2))
    } > BOOT2

    .text :
    {
        KEEP(*(.vectors))
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    .data :
    {
        . = ALIGN(4);
        rp2040_copy_start = .;
        *(.data*)
        . = ALIGN(4);
        rp2040_copy_end = .;
    } > RAM AT > FLASH
    rp2040_copy_load = LOADADDR(.data);

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        rp2040_zero_start = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        rp2040_zero_end = .;
    } > RAM

    rp2040_stack_top = ORIGIN(RAM) + LENGTH(RAM);
}

ASSERT(rp2040_zero_end + 4096 <= rp2040_stack_top, "RAM overflow: insufficient stack space");
