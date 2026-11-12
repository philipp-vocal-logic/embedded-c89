/* ESP32-C6 SRAM image layout. Usable HP SRAM starts at 0x40800000; the region
 * above 0x4086E610 is reserved by the ROM bootloader. embedded-control sets PC
 * to the ELF entry point (esp32c6_entry at 0x40800000). */
MEMORY
{
    RAM   (rwx) : ORIGIN = 0x40800000, LENGTH = 440K
}

ENTRY(esp32c6_entry)

SECTIONS
{
    .text :
    {
        KEEP(*(.entry))
        *(.text*)
        *(.rodata*)
        *(.srodata*)
        . = ALIGN(4);
    } > RAM

    .data :
    {
        . = ALIGN(4);
        port_copy_start = .;
        *(.data*)
        *(.sdata*)
        . = ALIGN(4);
        port_copy_end = .;
    } > RAM
    port_copy_load = LOADADDR(.data);

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        port_zero_start = .;
        *(.bss*)
        *(.sbss*)
        *(COMMON)
        . = ALIGN(4);
        port_zero_end = .;
    } > RAM

    port_stack_top = ORIGIN(RAM) + LENGTH(RAM);
}

ASSERT(port_zero_end + 4096 <= port_stack_top, "RAM overflow: insufficient stack space");
