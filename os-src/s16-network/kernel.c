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
#include "pci.h"
#include "nic.h"
#include "net.h"
#include "string.h"
#include "multiboot.h"

extern char kernel_end[];


static void init(void *arg)
{
    (void)arg;
    if (!ata_init()) panic("no disk");
    if (fs_mount()) panic("not a 0xFS filesystem");
    printk("PCI devices:\n");
    pci_scan();
    if (nic_init()) printk("no RTL8139 found (run with: -netdev user,id=n0 -device rtl8139,netdev=n0)\n");
    else {
        u8 m[6]; nic_mac(m);
        printk("rtl8139: MAC %02x:%02x:%02x:%02x:%02x:%02x\n", m[0], m[1], m[2], m[3], m[4], m[5]);
        /* A raw broadcast frame: dst ff:ff:ff:ff:ff:ff, src = our MAC, ethertype 0x88B5 (local experimental). */
        u8 fr[64] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };
        for (int i = 0; i < 6; i++) fr[6 + i] = m[i];
        fr[12] = 0x88; fr[13] = 0xB5;
        const char *msg = "hello from 0xday os";
        for (int i = 0; msg[i]; i++) fr[14 + i] = (u8)msg[i];
        printk("sent test frame: %s\n", nic_send(fr, 14 + 19) == 0 ? "ok" : "FAILED");
        net_init();
        printk("network up: 10.0.2.15, gateway 10.0.2.2. udp echo on port 7777\n");
    }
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
    printk("0xday os  stage 16: networking\n");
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
    task_create("init", init, 0);
    sti();
    for (;;) hlt();                  /* this is the idle task: runs only when nothing else can */
}
