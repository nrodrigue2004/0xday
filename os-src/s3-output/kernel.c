#include "types.h"
#include "printk.h"
#include "vga.h"

#define MULTIBOOT_MAGIC 0x2BADB002

extern char kernel_end[];   /* from linker.ld */

void kmain(u32 magic, u32 mbi)
{
    console_init();
    vga_color(VGA_LGREEN, VGA_BLACK);
    printk("0xday os  stage 3: output\n");
    vga_color(VGA_GREY, VGA_BLACK);

    if (magic != MULTIBOOT_MAGIC) panic("not started by a Multiboot loader");

    printk("multiboot info at %p, kernel ends at %p\n", (void *)mbi, (void *)kernel_end);
    printk("printk test: %d %u %x %08x %c %s %%\n", -42, 42u, 0xBEEFu, 0xC0DEu, 'k', "ok");

    /* Scroll test: remove it once you trust it. */
    for (int i = 0; i < 30; i++) printk("line %02d\n", i);

    printk("done. halting.\n");
    /* panic("test panic");   <- uncomment to see the red screen */
    for (;;) __asm__ volatile ("hlt");
}
