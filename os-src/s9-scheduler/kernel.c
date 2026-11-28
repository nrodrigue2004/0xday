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
#include "string.h"
#include "multiboot.h"

extern char kernel_end[];


static volatile u32 count[3];

static void worker(void *arg)
{
    volatile u32 *c = (volatile u32 *)arg;
    for (;;) (*c)++;                  /* pure CPU burn: only preemption lets the others run */
}

static void sleeper(void *arg)
{
    (void)arg;
    for (int i = 1; i <= 3; i++) { task_sleep(100); printk("[sleeper] woke up #%d at tick %u\n", i, timer_ticks()); }
}

static void short_lived(void *arg)
{
    (void)arg;
    printk("[short-lived] running, then exiting\n");
}

static void monitor(void *arg)
{
    (void)arg;
    for (int s = 1; s <= 3; s++) {
        task_sleep(100);
        printk("[monitor] t=%us  a=%u b=%u c=%u\n", s, count[0], count[1], count[2]);
    }
    printk("[monitor] done\n");
}

void kmain(u32 magic, u32 mbi)
{
    (void)mbi;
    console_init();
    vga_color(VGA_LGREEN, VGA_BLACK);
    printk("0xday os  stage 9: tasks and scheduler\n");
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

    task_create("counter-a", worker, (void *)&count[0]);
    task_create("counter-b", worker, (void *)&count[1]);
    task_create("counter-c", worker, (void *)&count[2]);
    task_create("sleeper", sleeper, 0);
    task_create("short-lived", short_lived, 0);
    task_create("monitor", monitor, 0);

    sti();
    printk("scheduler on, %d tasks\n", 6);
    for (;;) hlt();                  /* this is the idle task: runs only when nothing else can */
}
