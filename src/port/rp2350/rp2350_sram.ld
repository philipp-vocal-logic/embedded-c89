/* RP2350 SRAM image layout: everything runs from SRAM. embedded-control loads
 * the image after reset halt and starts it from the vector table at 0x20000000. */
MEMORY
{
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 520K
}

ENTRY(rp2350_reset)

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
        rp2350_copy_start = .;
        *(.data*)
        . = ALIGN(4);
        rp2350_copy_end = .;
    } > RAM
    rp2350_copy_load = LOADADDR(.data);

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        rp2350_zero_start = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        rp2350_zero_end = .;
    } > RAM

    rp2350_stack_top = ORIGIN(RAM) + LENGTH(RAM);
}

ASSERT(rp2350_zero_end + 4096 <= rp2350_stack_top, "RAM overflow: insufficient stack space");
