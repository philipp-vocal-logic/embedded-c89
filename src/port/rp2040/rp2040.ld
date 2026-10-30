/* RP2040 memory layout. The first 256 bytes of flash are reserved for the
 * boot2 second-stage loader, which is not part of this scaffold (see README). */
MEMORY
{
    BOOT2 (rx)  : ORIGIN = 0x10000000, LENGTH = 256
    FLASH (rx)  : ORIGIN = 0x10000100, LENGTH = 2048K - 256
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 256K
}

ENTRY(rp2040_reset)

SECTIONS
{
    .text :
    {
        KEEP(*(.vectors))
        *(.text*)
        *(.rodata*)
    } > FLASH

    .data :
    {
        rp2040_copy_start = .;
        *(.data*)
        rp2040_copy_end = .;
    } > RAM AT > FLASH
    rp2040_copy_load = LOADADDR(.data);

    .bss (NOLOAD) :
    {
        rp2040_zero_start = .;
        *(.bss*)
        *(COMMON)
        rp2040_zero_end = .;
    } > RAM

    rp2040_stack_top = ORIGIN(RAM) + LENGTH(RAM);
}
