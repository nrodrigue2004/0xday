#include "types.h"
#include "printk.h"
#include "vga.h"
#include "gdt.h"
#include "idt.h"
#include "pic.h"
#include "cpu.h"
#include "timer.h"
#include "keyboard.h"
#include "smp.h"
#include "multiboot.h"

extern char kernel_end[];


void kmain(u32 magic, u32 mbi)
{
    (void)mbi;
    console_init();
    vga_color(VGA_LGREEN, VGA_BLACK);
    printk("0xday os  stage 19: multicore\n");
    vga_color(VGA_GREY, VGA_BLACK);

    if (magic != MULTIBOOT_MAGIC) panic("not started by a Multiboot loader");

    gdt_init();
    pic_init();            /* remap before the IDT can deliver IRQs */
    idt_init();
    printk("gdt and idt loaded\n");

    timer_init();
    sti();

    int n = acpi_find_cpus();
    printk("acpi: %d CPUs in the MADT, local APIC at %p\n", n, (void *)lapic_phys_addr());
    lapic_init();
    bsp_id = lapic_id();
    printk("this is the bootstrap processor: apic id %u\n", bsp_id);

    smp_start_aps();
    int up = 0;
    for (int i = 0; i < ncpus; i++) up += cpus[i].started;
    printk("%d of %d CPUs running\n\n", up, ncpus);

    extern volatile u32 counter_racy, counter_locked;
    extern void run_phase(u32);
    u32 want = (u32)ncpus * 100000;
    run_phase(1);
    printk("no lock: counter = %u, expected %u, lost %u updates\n", counter_racy, want, want - counter_racy);
    run_phase(2);
    printk("spinlock: counter = %u, expected %u, lost %u updates\n", counter_locked, want, want - counter_locked);
    for (int i = 0; i < ncpus; i++) printk("cpu %d did %u iterations\n", i, cpus[i].loops);
    for (;;) hlt();
}
