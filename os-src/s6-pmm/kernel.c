#include "types.h"
#include "printk.h"
#include "vga.h"
#include "gdt.h"
#include "idt.h"
#include "pic.h"
#include "cpu.h"
#include "timer.h"
#include "keyboard.h"
#include "pmm.h"
#include "multiboot.h"

extern char kernel_end[];


void kmain(u32 magic, u32 mbi)
{
    (void)mbi;
    console_init();
    vga_color(VGA_LGREEN, VGA_BLACK);
    printk("0xday os  stage 6: physical memory\n");
    vga_color(VGA_GREY, VGA_BLACK);

    if (magic != MULTIBOOT_MAGIC) panic("not started by a Multiboot loader");

    gdt_init();
    pic_init();            /* remap before the IDT can deliver IRQs */
    idt_init();
    printk("gdt and idt loaded\n");

    pmm_init((struct multiboot_info *)mbi);
    printk("usable frames: %u (%u MiB), kernel ends at %p\n", pmm_total_frames(),
           pmm_total_frames() * 4 / 1024, (void *)kernel_end);

    u32 a = pmm_alloc_frame(), b = pmm_alloc_frame(), c = pmm_alloc_frame();
    printk("allocated frames: %p %p %p (free now %u)\n", (void *)a, (void *)b, (void *)c, pmm_free_frames());
    pmm_free_frame(b);
    u32 d = pmm_alloc_frame();
    printk("freed %p, next alloc gave %p\n", (void *)b, (void *)d);

    /* Exhaustion test: take everything, check the count reaches 0, give it all back. */
    u32 got = 0;
    while (pmm_alloc_frame()) got++;
    printk("drained %u frames, free now %u\n", got, pmm_free_frames());
    for (;;) hlt();
}
