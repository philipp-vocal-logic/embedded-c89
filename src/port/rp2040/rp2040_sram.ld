/* RP2040 SRAM image layout: everything runs from SRAM, no boot2. embedded-control
 * loads the image after reset halt and starts it from the vector table at
 * 0x20000000 (VTOR, SP, PC). The .data copy in startup.c is a self-copy here. */
MEMORY
{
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
        . = ALIGN(4);
    } > RAM

    .data :
    {
        . = ALIGN(4);
        rp2040_copy_start = .;
        *(.data*)
        . = ALIGN(4);
        rp2040_copy_end = .;
    } > RAM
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
