#include "types.h"
#include "printk.h"
#include "vga.h"
#include "string.h"

extern void idt64_init(void);
extern char kernel_end[];

struct mb_info { u32 flags, mem_lower, mem_upper, boot_dev, cmdline, mods_count, mods_addr, syms[4], mmap_length, mmap_addr; } __attribute__((packed));
struct mb_mmap { u32 size; u64 addr, len; u32 type; } __attribute__((packed));

static inline u64 rdmsr(u32 msr) { u32 lo, hi; __asm__ volatile ("rdmsr" : "=a"(lo), "=d"(hi) : "c"(msr)); return ((u64)hi << 32) | lo; }
static inline u64 read_cr(int n)
{
    u64 v;
    if (n == 3) __asm__ volatile ("mov %%cr3, %0" : "=r"(v)); else if (n == 4) __asm__ volatile ("mov %%cr4, %0" : "=r"(v)); else __asm__ volatile ("mov %%cr0, %0" : "=r"(v));
    return v;
}

/* ---- 4-level paging ---- */
#define P   1ull
#define RW  2ull
#define PS  0x80ull
#define NX  (1ull << 63)
#define ADDR(e) ((e) & 0x000FFFFFFFFFF000ull)

/* Print how the CPU translates one virtual address: PML4 -> PDPT -> PD -> PT. */
static void walk(u64 va)
{
    printk("translate %p\n", (void *)va);
    u64 *t = (u64 *)ADDR(read_cr(3));
    static const char *lvl[4] = { "PML4", "PDPT", "PD  ", "PT  " };
    for (int l = 0; l < 4; l++) {
        int idx = (int)((va >> (39 - 9 * l)) & 0x1FF);
        u64 e = t[idx];
        printk("  %s[%3d] = %016lx  %s%s%s%s\n", lvl[l], idx, e, (e & P) ? "P " : "- ", (e & RW) ? "RW " : "R- ", (e & NX) ? "NX " : "X  ", (e & PS) ? "PS(huge page)" : "");
        if (!(e & P)) { printk("  -> not mapped: page fault\n"); return; }
        if ((e & PS) && l >= 1) {
            u64 size = l == 1 ? 1ull << 30 : 1ull << 21;
            printk("  -> physical %p\n", (void *)((ADDR(e) & ~(size - 1)) | (va & (size - 1))));
            return;
        }
        t = (u64 *)ADDR(e);
        if (l == 3) printk("  -> physical %p\n", (void *)(ADDR(e) | (va & 0xFFF)));
    }
}

static u64 pool[8][512] __attribute__((aligned(4096)));    /* page tables for new mappings; physical == virtual here */
static int pool_used;

/* Map one 4 KiB page, creating missing tables on the way down. */
static void map_page(u64 va, u64 pa, u64 flags)
{
    u64 *t = (u64 *)ADDR(read_cr(3));
    for (int l = 0; l < 3; l++) {
        int idx = (int)((va >> (39 - 9 * l)) & 0x1FF);
        if (!(t[idx] & P)) { memset(pool[pool_used], 0, 4096); t[idx] = (u64)pool[pool_used++] | P | RW; }
        t = (u64 *)ADDR(t[idx]);
    }
    t[(va >> 12) & 0x1FF] = pa | flags | P;
    __asm__ volatile ("invlpg (%0)" : : "r"(va) : "memory");
}

static u8 code_page[4096] __attribute__((aligned(4096)));

void kmain64(u32 magic, u32 mbi_addr)
{
    console_init();
    vga_color(VGA_LGREEN, VGA_BLACK);
    printk("0xday os  stage 18: 64-bit long mode\n");
    vga_color(VGA_GREY, VGA_BLACK);
    if (magic != 0x2BADB002) panic("not started by a Multiboot loader");

    idt64_init();
    printk("sizeof(void *) = %lu, sizeof(long) = %lu, running at %p\n", (u64)sizeof(void *), (u64)sizeof(long), (void *)kmain64);

    u32 a, b, c, d;
    __asm__ volatile ("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(0));
    char vendor[13]; memcpy(vendor, &b, 4); memcpy(vendor + 4, &d, 4); memcpy(vendor + 8, &c, 4); vendor[12] = 0;
    __asm__ volatile ("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(0x80000001));
    printk("cpu: %s  NX=%s  1GiB pages=%s  syscall=%s\n", vendor, (d >> 20) & 1 ? "yes" : "no", (d >> 26) & 1 ? "yes" : "no", (d >> 11) & 1 ? "yes" : "no");
    u64 efer = rdmsr(0xC0000080);
    printk("cr0=%lx cr3=%lx cr4=%lx efer=%lx (LME=%u LMA=%u NXE=%u)\n", read_cr(0), read_cr(3), read_cr(4), efer,
           (u32)(efer >> 8) & 1, (u32)(efer >> 10) & 1, (u32)(efer >> 11) & 1);

    struct mb_info *mi = (struct mb_info *)(u64)mbi_addr;
    u64 usable = 0;
    for (u8 *p = (u8 *)(u64)mi->mmap_addr; p < (u8 *)(u64)(mi->mmap_addr + mi->mmap_length); p += ((struct mb_mmap *)p)->size + 4) {
        struct mb_mmap *e = (struct mb_mmap *)p;
        if (e->type == 1) usable += e->len;
    }
    printk("memory: %lu MiB usable (64-bit addresses, so no 4 GiB ceiling)\n\n", usable >> 20);

    walk((u64)kmain64);                         /* inside a 2 MiB huge page: stops at the PD level */
    walk(0x40000000);                           /* not mapped yet */

    /* Map a fresh virtual page, put a `ret` instruction in it, call it. */
    code_page[0] = 0xC3;
    map_page(0x40000000, (u64)code_page, RW);   /* executable (no NX) */
    printk("\n");
    walk(0x40000000);
    ((void (*)(void))0x40000000)();
    printk("called code at 0x40000000: it ran and returned\n\n");

    map_page(0x40000000, (u64)code_page, RW | NX);   /* same page, now no-execute */
    walk(0x40000000);
    printk("calling it again, now marked NX...\n");
    ((void (*)(void))0x40000000)();             /* instruction fetch from an NX page: #PF */
    printk("NOT REACHED: NX is not working\n");
    for (;;) __asm__ volatile ("hlt");
}
