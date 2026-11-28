#include "vmm.h"
#include "pmm.h"
#include "string.h"
#include "printk.h"
#include "cpu.h"

/* Two-level 32-bit paging. RAM is identity-mapped (virtual == physical) in every directory, so the
 * kernel can reach any frame it allocates, including page tables, no matter which cr3 is active.
 *
 * Address-space layout:
 *   0x00000000 - RAM top   kernel: identity map (shared page tables, supervisor only)
 *   0x40000000 - 0x50000000 user programs (private per process)
 *   0xD0000000 - 0xE0000000 kernel heap (page tables pre-created so every directory shares them) */
#define USER_PDE_FIRST 256     /* 0x40000000 >> 22 */
#define USER_PDE_LAST  320     /* 0x50000000 >> 22 */
#define HEAP_PDE_FIRST 832     /* 0xD0000000 >> 22 */
#define HEAP_PDE_LAST  896     /* 0xE0000000 >> 22 */

static pde_t *kdir;

pde_t *vmm_kernel_dir(void) { return kdir; }

static inline void invlpg(u32 v) { __asm__ volatile ("invlpg (%0)" : : "r"(v) : "memory"); }

static u32 *new_table(void)
{
    u32 f = pmm_alloc_frame();
    if (!f) return 0;
    memset((void *)f, 0, PAGE_SIZE);
    return (u32 *)f;
}

int vmm_map_in(pde_t *dir, u32 virt, u32 phys, u32 flags)
{
    u32 di = virt >> 22, ti = (virt >> 12) & 0x3FF;
    if (!(dir[di] & PTE_P)) {
        u32 *t = new_table();
        if (!t) return -1;
        dir[di] = (u32)t | PTE_P | PTE_RW | (flags & PTE_US);
    }
    u32 *t = (u32 *)(dir[di] & ~0xFFFu);
    t[ti] = (phys & ~0xFFFu) | (flags & 0xFFF) | PTE_P;
    invlpg(virt);
    return 0;
}

void vmm_unmap_in(pde_t *dir, u32 virt)
{
    u32 di = virt >> 22, ti = (virt >> 12) & 0x3FF;
    if (!(dir[di] & PTE_P)) return;
    ((u32 *)(dir[di] & ~0xFFFu))[ti] = 0;
    invlpg(virt);
}

u32 vmm_phys_in(pde_t *dir, u32 virt)
{
    u32 di = virt >> 22, ti = (virt >> 12) & 0x3FF;
    if (!(dir[di] & PTE_P)) return 0;
    u32 e = ((u32 *)(dir[di] & ~0xFFFu))[ti];
    return (e & PTE_P) ? (e & ~0xFFFu) | (virt & 0xFFF) : 0;
}

/* Walk the real page tables: a pointer from user mode is only good if every page it touches is
 * present and has the user bit set in BOTH the directory and the table entry. */
int vmm_user_ok(pde_t *dir, u32 virt, u32 len)
{
    if (!len) return 1;
    u32 end = virt + len - 1;
    if (end < virt) return 0;                         /* wrapped around */
    for (u32 p = virt & ~0xFFFu; p <= end; p += PAGE_SIZE) {
        u32 de = dir[p >> 22];
        if (!(de & PTE_P) || !(de & PTE_US)) return 0;
        u32 e = ((u32 *)(de & ~0xFFFu))[(p >> 12) & 0x3FF];
        if (!(e & PTE_P) || !(e & PTE_US)) return 0;
        if (p + PAGE_SIZE < p) break;
    }
    return 1;
}

pde_t *vmm_new_dir(void)
{
    pde_t *d = (pde_t *)new_table();
    if (!d) return 0;
    memcpy(d, kdir, PAGE_SIZE);                       /* shares the kernel's page tables */
    for (int i = USER_PDE_FIRST; i < USER_PDE_LAST; i++) d[i] = 0;
    return d;
}

void vmm_free_dir(pde_t *d)
{
    for (int i = USER_PDE_FIRST; i < USER_PDE_LAST; i++) {
        if (!(d[i] & PTE_P)) continue;
        u32 *t = (u32 *)(d[i] & ~0xFFFu);
        for (int j = 0; j < 1024; j++)
            if (t[j] & PTE_P) pmm_free_frame(t[j] & ~0xFFFu);
        pmm_free_frame((u32)t);
    }
    pmm_free_frame((u32)d);
}

void vmm_switch(pde_t *dir) { __asm__ volatile ("mov %0, %%cr3" : : "r"((u32)dir) : "memory"); }

int  vmm_map(u32 v, u32 p, u32 f) { return vmm_map_in(kdir, v, p, f); }
void vmm_unmap(u32 v)             { vmm_unmap_in(kdir, v); }
u32  vmm_virt_to_phys(u32 v)      { return vmm_phys_in(kdir, v); }

/* Make [from, to) read-only in the kernel's own page tables (shared by every process). With CR0.WP
 * set the CPU enforces this even against ring 0, so a stray kernel write to code or constants
 * becomes a page fault instead of silent corruption. */
void vmm_protect_ro(u32 from, u32 to)
{
    for (u32 a = from & ~0xFFFu; a < to; a += PAGE_SIZE) {
        u32 *t = (u32 *)(kdir[a >> 22] & ~0xFFFu);
        t[(a >> 12) & 0x3FF] &= ~(u32)PTE_RW;
        invlpg(a);
    }
}

void vmm_init(void)
{
    kdir = (pde_t *)new_table();
    if (!kdir) panic("vmm: no memory for the page directory");

    u32 top = pmm_max_phys();
    if (top < 0x100000) top = 0x100000;
    if (top > 0x40000000) top = 0x40000000;           /* identity map stops below the user region */
    for (u32 a = 0; a < top; a += PAGE_SIZE)
        if (vmm_map_in(kdir, a, a, PTE_RW)) panic("vmm: out of memory building the identity map");

    /* Create the heap's page tables up front. If they were created lazily, a process directory
     * copied from kdir earlier would never see tables added later. */
    for (int i = HEAP_PDE_FIRST; i < HEAP_PDE_LAST; i++) {
        u32 *t = new_table();
        if (!t) panic("vmm: out of memory for heap tables");
        kdir[i] = (u32)t | PTE_P | PTE_RW;
    }

    vmm_switch(kdir);
    u32 cr0;
    __asm__ volatile ("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000u | 0x00010000u;                 /* PG | WP */
    __asm__ volatile ("mov %0, %%cr0" : : "r"(cr0));
}
