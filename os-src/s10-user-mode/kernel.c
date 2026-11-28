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


extern const u8 hello_start[], hello_end[], evil_start[], evil_end[];

static void launcher(void *arg)
{
    (void)arg;
    printk("[launcher] starting hello\n");
    user_run(hello_start, (u32)(hello_end - hello_start), "hello");
    printk("[launcher] starting evil (writes to kernel memory)\n");
    user_run(evil_start, (u32)(evil_end - evil_start), "evil");
    printk("[launcher] kernel still alive after both. done.\n");
}

void kmain(u32 magic, u32 mbi)
{
    (void)mbi;
    console_init();
    vga_color(VGA_LGREEN, VGA_BLACK);
    printk("0xday os  stage 10: system calls and user mode\n");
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
