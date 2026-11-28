#include "gdt.h"
#include "types.h"

struct gdt_entry {
    u16 limit_low, base_low;
    u8  base_mid, access, gran, base_high;
} __attribute__((packed));

struct gdt_ptr { u16 limit; u32 base; } __attribute__((packed));

static struct gdt_entry gdt[6];
static struct gdt_ptr   gp;
struct tss_entry { u32 prev, esp0, ss0, unused[22], iomap_base; } __attribute__((packed));
static struct tss_entry tss;

void tss_set_kstack(u32 esp0) { tss.esp0 = esp0; }

extern void gdt_flush(u32 ptr);   /* arch.asm */

static void set(int i, u32 base, u32 limit, u8 access, u8 gran)
{
    gdt[i].base_low   = base & 0xFFFF;
    gdt[i].base_mid   = (base >> 16) & 0xFF;
    gdt[i].base_high  = (base >> 24) & 0xFF;
    gdt[i].limit_low  = limit & 0xFFFF;
    gdt[i].gran       = (u8)(((limit >> 16) & 0x0F) | (gran & 0xF0));
    gdt[i].access     = access;
}

/* Flat model: every segment spans all 4 GiB. Segmentation is effectively off;
 * the GDT is only here to define privilege rings and to satisfy the CPU. */
void gdt_init(void)
{
    gp.limit = sizeof(gdt) - 1;
    gp.base  = (u32)&gdt;
    set(0, 0, 0,          0x00, 0x00);   /* null descriptor: required */
    set(1, 0, 0xFFFFFFFF, 0x9A, 0xCF);   /* kernel code: present, ring 0, exec/read; 4 KiB gran, 32-bit */
    set(2, 0, 0xFFFFFFFF, 0x92, 0xCF);   /* kernel data: present, ring 0, read/write */
    set(3, 0, 0xFFFFFFFF, 0xFA, 0xCF);   /* user code: ring 3 */
    set(4, 0, 0xFFFFFFFF, 0xF2, 0xCF);   /* user data: ring 3 */

    /* The TSS: when ring 3 enters the kernel, the CPU loads ss:esp from here to get a trusted stack. */
    tss.ss0  = SEL_KDATA;
    tss.iomap_base = sizeof(tss);        /* no I/O permission bitmap: ring 3 gets no port access */
    set(5, (u32)&tss, sizeof(tss) - 1, 0x89, 0x00);   /* present, 32-bit TSS (available) */
    gdt_flush((u32)&gp);
    __asm__ volatile ("ltr %%ax" : : "a"(SEL_TSS));
}
