#include "types.h"
#include "printk.h"
#include "vga.h"
#include "gdt.h"
#include "idt.h"
#include "pic.h"
#include "cpu.h"
#include "timer.h"
#include "keyboard.h"

#define MULTIBOOT_MAGIC 0x2BADB002


void kmain(u32 magic, u32 mbi)
{
    (void)mbi;
    console_init();
    vga_color(VGA_LGREEN, VGA_BLACK);
    printk("0xday os  stage 5: IRQs, timer, keyboard\n");
    vga_color(VGA_GREY, VGA_BLACK);

    if (magic != MULTIBOOT_MAGIC) panic("not started by a Multiboot loader");

    gdt_init();
    pic_init();            /* remap before the IDT can deliver IRQs */
    idt_init();
    printk("gdt and idt loaded\n");

    timer_init();
    keyboard_init();
    sti();                                           /* from here interrupts are live */
    printk("timer at %d Hz, keyboard ready. type something:\n", TIMER_HZ);

    u32 last = 0;
    for (;;) {
        int c = kb_getc();
        if (c >= 0) console_putc((char)c);
        u32 t = timer_ticks();
        if (t / TIMER_HZ != last) {                  /* once per second */
            last = t / TIMER_HZ;
            printk("[uptime %us]\n", last);
        }
        hlt();                                       /* sleep until the next interrupt */
    }
}
