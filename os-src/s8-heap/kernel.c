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
#include "vmm.h"
#include "heap.h"
#include "string.h"
#include "multiboot.h"

extern char kernel_end[];


void kmain(u32 magic, u32 mbi)
{
    (void)mbi;
    console_init();
    vga_color(VGA_LGREEN, VGA_BLACK);
    printk("0xday os  stage 8: kernel heap\n");
    vga_color(VGA_GREY, VGA_BLACK);

    if (magic != MULTIBOOT_MAGIC) panic("not started by a Multiboot loader");

    gdt_init();
    pic_init();            /* remap before the IDT can deliver IRQs */
    idt_init();
    printk("gdt and idt loaded\n");

    pmm_init((struct multiboot_info *)mbi);
    printk("usable frames: %u (%u MiB), kernel ends at %p\n", pmm_total_frames(),
           pmm_total_frames() * 4 / 1024, (void *)kernel_end);

    vmm_init();
    printk("paging on. cr3=%p\n", (void *)vmm_kernel_dir());

    heap_init();
    u32 used, fr, n;
    heap_stats(&used, &fr, &n);
    printk("heap ready: %u free bytes in %u block(s)\n", fr, n);

    char *a = kmalloc(100), *b = kmalloc(200), *c = kmalloc(50);
    printk("a=%p b=%p c=%p (16-byte aligned: %s)\n", a, b, c, ((u32)a | (u32)b | (u32)c) % 16 ? "NO" : "yes");
    memset(a, 'A', 100); memset(b, 'B', 200); memset(c, 'C', 50);

    kfree(b);                      /* hole in the middle */
    char *d = kmalloc(150);        /* must reuse the hole (first fit) */
    printk("freed b, d=%p reuses it: %s\n", d, d == b ? "yes" : "no");

    kfree(a); kfree(c); kfree(d);  /* everything back: should coalesce into one block */
    heap_stats(&used, &fr, &n);
    printk("after freeing all: used=%u free=%u blocks=%u check=%d\n", used, fr, n, heap_check());

    /* Stress: 1000 allocations of mixed sizes, free in a scrambled order, grow across pages. */
    void *p[1000];
    for (int i = 0; i < 1000; i++) { p[i] = kmalloc(16 + (i * 37) % 700); memset(p[i], i & 0xFF, 16); }
    heap_stats(&used, &fr, &n);
    printk("stress: used=%u bytes in %u blocks, check=%d\n", used, n, heap_check());
    for (int i = 0; i < 1000; i += 2) kfree(p[i]);
    for (int i = 1; i < 1000; i += 2) kfree(p[i]);
    heap_stats(&used, &fr, &n);
    printk("stress freed: used=%u free=%u blocks=%u check=%d\n", used, fr, n, heap_check());

    printk("double free test (should panic):\n");
    char *z = kmalloc(8);
    kfree(z);
    kfree(z);
    for (;;) hlt();
}
