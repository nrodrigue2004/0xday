#include "elf.h"
#include "pmm.h"
#include "string.h"
#include "printk.h"
#include "user.h"

/* Never trust the file: it is input from outside the kernel. Every offset and size is checked
 * before use, and every segment must land inside the user region. */
u32 elf_load(pde_t *dir, const u8 *img, u32 len)
{
    if (len < sizeof(struct elf32_ehdr)) return 0;
    const struct elf32_ehdr *eh = (const struct elf32_ehdr *)img;
    if (eh->ident[0] != 0x7F || eh->ident[1] != 'E' || eh->ident[2] != 'L' || eh->ident[3] != 'F') return 0;
    if (eh->ident[4] != 1 || eh->ident[5] != 1) return 0;     /* 32-bit, little endian */
    if (eh->type != 2 || eh->machine != 3) return 0;          /* executable, i386 */
    if (eh->phentsize != sizeof(struct elf32_phdr) || eh->phnum == 0 || eh->phnum > 16) return 0;
    if (eh->phoff > len || eh->phnum * sizeof(struct elf32_phdr) > len - eh->phoff) return 0;

    const struct elf32_phdr *ph = (const struct elf32_phdr *)(img + eh->phoff);
    for (int i = 0; i < eh->phnum; i++) {
        if (ph[i].type != PT_LOAD) continue;
        u32 va = ph[i].vaddr, fsz = ph[i].filesz, msz = ph[i].memsz;
        if (fsz > msz) return 0;
        if (ph[i].offset > len || fsz > len - ph[i].offset) return 0;
        if (va < USER_BASE || msz > USER_LIMIT - USER_BASE || va > USER_LIMIT - msz) return 0;

        for (u32 off = 0; off < msz; off += PAGE_SIZE) {
            u32 page = (va + off) & ~0xFFFu;
            u32 f = vmm_phys_in(dir, page);
            if (!f) {                                          /* segments may share a page */
                f = pmm_alloc_frame();
                if (!f) return 0;
                memset((void *)f, 0, PAGE_SIZE);               /* identity map: write via the physical address */
                if (vmm_map_in(dir, page, f, PTE_RW | PTE_US)) return 0;
            }
        }
        /* Copy file bytes page by page through the physical addresses (bss stays zero). */
        for (u32 off = 0; off < fsz; ) {
            u32 a = va + off;
            u32 chunk = PAGE_SIZE - (a & 0xFFF);
            if (chunk > fsz - off) chunk = fsz - off;
            memcpy((void *)vmm_phys_in(dir, a), img + ph[i].offset + off, chunk);
            off += chunk;
        }
    }
    if (eh->entry < USER_BASE || eh->entry >= USER_LIMIT) return 0;
    return eh->entry;
}
