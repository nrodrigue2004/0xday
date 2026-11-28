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
#include "ata.h"
#include "fs.h"
#include "file.h"
#include "io.h"
#include "harden.h"
#include "string.h"
#include "multiboot.h"

extern char kernel_end[];


static void init(void *arg)
{
    (void)arg;
    if (!ata_init()) panic("no disk");
    if (fs_mount()) panic("not a 0xFS filesystem");
    char av[1][64] = { "sh" };
    u32 pid = proc_spawn("/bin/sh", 1, av, file_console(), file_console(), file_console());
    if (!pid) panic("cannot start /bin/sh");
    proc_wait(pid);
    printk("\n[init] shell exited. power off.\n");
    outw(0x604, 0x2000); outw(0xB004, 0x2000);
    for (;;) hlt();
}

void kmain(u32 magic, u32 mbi)
{
    (void)mbi;
    console_init();
    vga_color(VGA_LGREEN, VGA_BLACK);
    printk("0xday os  stage 20: hardening\n");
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

    harden_init();
    heap_init();
    timer_init();
    keyboard_init();
    sched_init();
    task_create("init", init, 0);
    sti();
    for (;;) hlt();                  /* this is the idle task: runs only when nothing else can */
}
