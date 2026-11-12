/* RP2350 flash image layout. The bootrom configures QSPI XIP directly and scans
 * the first 4 KiB of flash for the PICOBIN IMAGE_DEF block (.image_block), then
 * boots from the Cortex-M33 vector table at 0x10000000. */
MEMORY
{
    FLASH (rx)  : ORIGIN = 0x10000000, LENGTH = 4096K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 520K
}

ENTRY(port_reset)

SECTIONS
{
    .text :
    {
        KEEP(*(.vectors))
        KEEP(*(.image_block))
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    .data :
    {
        . = ALIGN(4);
        port_copy_start = .;
        *(.data*)
        . = ALIGN(4);
        port_copy_end = .;
    } > RAM AT > FLASH
    port_copy_load = LOADADDR(.data);

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        port_zero_start = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        port_zero_end = .;
    } > RAM

    port_stack_top = ORIGIN(RAM) + LENGTH(RAM);
}

ASSERT(port_zero_end + 4096 <= port_stack_top, "RAM overflow: insufficient stack space");
