#include "vmm.h"
#include "pmm.h"
#include "string.h"
#include "printk.h"
#include "cpu.h"

/* Two-level 32-bit paging: a page directory of 1024 entries, each pointing at a page table
 * of 1024 entries, each mapping one 4 KiB page. Virtual address = [dir:10][table:10][offset:12].
 * RAM is identity-mapped (virtual == physical) so the kernel can touch any frame it allocates,
 * including the page tables themselves. */
static pde_t *kdir;

pde_t *vmm_kernel_dir(void) { return kdir; }

static inline void invlpg(u32 v) { __asm__ volatile ("invlpg (%0)" : : "r"(v) : "memory"); }

static u32 *new_table(void)
{
    u32 f = pmm_alloc_frame();
    if (!f) return 0;
    memset((void *)f, 0, PAGE_SIZE);        /* identity map: physical address is usable as-is */
    return (u32 *)f;
}

int vmm_map(u32 virt, u32 phys, u32 flags)
{
    u32 di = virt >> 22, ti = (virt >> 12) & 0x3FF;
    if (!(kdir[di] & PTE_P)) {
        u32 *t = new_table();
        if (!t) return -1;
        kdir[di] = (u32)t | PTE_P | PTE_RW | (flags & PTE_US);
    }
    u32 *t = (u32 *)(kdir[di] & ~0xFFFu);
    t[ti] = (phys & ~0xFFFu) | (flags & 0xFFF) | PTE_P;
    invlpg(virt);
    return 0;
}

void vmm_unmap(u32 virt)
{
    u32 di = virt >> 22, ti = (virt >> 12) & 0x3FF;
    if (!(kdir[di] & PTE_P)) return;
    ((u32 *)(kdir[di] & ~0xFFFu))[ti] = 0;
    invlpg(virt);
}

u32 vmm_virt_to_phys(u32 virt)
{
    u32 di = virt >> 22, ti = (virt >> 12) & 0x3FF;
    if (!(kdir[di] & PTE_P)) return 0;
    u32 e = ((u32 *)(kdir[di] & ~0xFFFu))[ti];
    return (e & PTE_P) ? (e & ~0xFFFu) | (virt & 0xFFF) : 0;
}

void vmm_init(void)
{
    kdir = new_table();
    if (!kdir) panic("vmm: no memory for the page directory");

    /* Identity-map every usable byte of RAM, plus the first MiB (VGA at 0xB8000 lives there). */
    u32 top = pmm_max_phys();
    if (top < 0x100000) top = 0x100000;
    if (top > 0x40000000) top = 0x40000000;          /* cap at 1 GiB for now */
    for (u32 a = 0; a < top; a += PAGE_SIZE)
        if (vmm_map(a, a, PTE_RW)) panic("vmm: out of memory building the identity map");

    __asm__ volatile ("mov %0, %%cr3" : : "r"((u32)kdir));
    u32 cr0;
    __asm__ volatile ("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000u;                  /* PG: paging on */
    cr0 |= 0x00010000u;                  /* WP: ring 0 honours read-only pages too */
    __asm__ volatile ("mov %0, %%cr0" : : "r"(cr0));
}
