#include "types.h"
#include "printk.h"
#include "vga.h"
#include "gdt.h"
#include "idt.h"
#include "pic.h"
#include "cpu.h"

#define MULTIBOOT_MAGIC 0x2BADB002


void kmain(u32 magic, u32 mbi)
{
    (void)mbi;
    console_init();
    vga_color(VGA_LGREEN, VGA_BLACK);
    printk("0xday os  stage 4: GDT, IDT, exceptions\n");
    vga_color(VGA_GREY, VGA_BLACK);

    if (magic != MULTIBOOT_MAGIC) panic("not started by a Multiboot loader");

    gdt_init();
    pic_init();            /* remap before the IDT can deliver IRQs */
    idt_init();
    printk("gdt and idt loaded\n");

    __asm__ volatile ("int3");                       /* handled: prints and returns */
    printk("back from breakpoint\n");

    printk("dividing by zero...\n");
    /* Inline asm, because 1 / 0 in C is undefined behavior and the compiler may fold it away. */
    __asm__ volatile ("xor %%edx, %%edx; mov $1, %%eax; xor %%ecx, %%ecx; div %%ecx" : : : "eax", "ecx", "edx");
    for (;;) hlt();
}
