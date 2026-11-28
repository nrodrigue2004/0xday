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
#include "task.h"
#include "user.h"
#include "string.h"
#include "multiboot.h"

extern char kernel_end[];


extern const u8 hello_start[], hello_end[], count_start[], count_end[], evil_start[], evil_end[];
#define IMG(n) n##_start, (u32)(n##_end - n##_start)

static void launcher(void *arg)
{
    (void)arg;
    printk("[launcher] two hello processes and a counter, all at once\n");
    proc_exec(IMG(hello), "hello");
    proc_exec(IMG(hello), "hello");
    proc_exec(IMG(count), "count");
    while (proc_alive()) task_sleep(5);

    printk("[launcher] now a hostile program\n");
    proc_exec(IMG(evil), "evil");
    while (proc_alive()) task_sleep(5);

    u8 junk[64] = { 0x7F, 'E', 'L', 'F' };
    printk("[launcher] loading a corrupt ELF: pid %u (0 = rejected)\n", proc_exec(junk, sizeof junk, "junk"));
    printk("[launcher] kernel alive, done.\n");
}

void kmain(u32 magic, u32 mbi)
{
    (void)mbi;
    console_init();
    vga_color(VGA_LGREEN, VGA_BLACK);
    printk("0xday os  stage 11: ELF and per-process address spaces\n");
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
    timer_init();
    keyboard_init();
    sched_init();

    task_create("launcher", launcher, 0);

    sti();
    printk("scheduler on\n");
    for (;;) hlt();                  /* this is the idle task: runs only when nothing else can */
}
