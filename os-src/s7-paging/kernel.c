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
#include "multiboot.h"

extern char kernel_end[];


void kmain(u32 magic, u32 mbi)
{
    (void)mbi;
    console_init();
    vga_color(VGA_LGREEN, VGA_BLACK);
    printk("0xday os  stage 7: paging\n");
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

    /* Map a brand-new virtual address to a fresh frame, write through it, read the frame directly. */
    u32 virt = 0xD0000000, frame = pmm_alloc_frame();
    vmm_map(virt, frame, PTE_RW);
    *(volatile u32 *)virt = 0xCAFEBABE;
    printk("virt %p -> phys %p, value via physical: %x\n", (void *)virt, (void *)vmm_virt_to_phys(virt),
           *(volatile u32 *)frame);

    /* Two virtual addresses, one frame: aliasing. */
    vmm_map(0xD0001000, frame, PTE_RW);
    printk("alias read: %x\n", *(volatile u32 *)0xD0001000);

    vmm_unmap(virt);
    printk("unmapped. touching it now should page fault:\n");
    printk("%x\n", *(volatile u32 *)virt);                /* #PF: not present */
    for (;;) hlt();
}
