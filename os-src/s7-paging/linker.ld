ENTRY(_start)

SECTIONS
{
    . = 1M;                      /* conventional load address: above the BIOS/VGA holes */

    .text   : ALIGN(4K) { *(.multiboot) *(.text .text.*) }   /* header must be in the first 8 KiB */
    .rodata : ALIGN(4K) { *(.rodata .rodata.*) }
    .data   : ALIGN(4K) { *(.data .data.*) }
    .bss    : ALIGN(4K) { *(COMMON) *(.bss .bss.*) }

    kernel_end = .;
}
