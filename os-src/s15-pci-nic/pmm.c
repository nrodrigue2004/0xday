#include "pmm.h"
#include "printk.h"
#include "string.h"

/* One bit per 4 KiB frame covering 4 GiB: 1,048,576 bits = 128 KiB. It lives in .bss. */
#define MAX_FRAMES (1u << 20)
static u32 bitmap[MAX_FRAMES / 32];
static u32 total, free_count, max_phys;
static u32 search_from;              /* next-fit hint */

extern char kernel_end[];

static inline void set_used(u32 f) { bitmap[f >> 5] |=  (1u << (f & 31)); }
static inline void set_free(u32 f) { bitmap[f >> 5] &= ~(1u << (f & 31)); }
static inline int  is_used(u32 f)  { return bitmap[f >> 5] & (1u << (f & 31)); }

void pmm_init(struct multiboot_info *mbi)
{
    memset(bitmap, 0xFF, sizeof bitmap);              /* start with everything used */
    if (!(mbi->flags & MB_INFO_MMAP)) panic("no memory map from the loader");

    u8 *p = (u8 *)mbi->mmap_addr, *end = p + mbi->mmap_length;
    printk("memory map:\n");
    while (p < end) {
        struct mmap_entry *e = (struct mmap_entry *)p;
        u64 a = e->addr, l = e->len;
        printk("  %08x-%08x  %s\n", (u32)a, (u32)(a + l), e->type == 1 ? "usable" : "reserved");
        if (e->type == 1 && a < 0x100000000ull) {
            if (a + l > 0x100000000ull) l = 0x100000000ull - a;
            u32 first = (u32)((a + FRAME_SIZE - 1) / FRAME_SIZE);   /* round start up */
            u32 last  = (u32)((a + l) / FRAME_SIZE);                /* round end down */
            for (u32 f = first; f < last; f++) { set_free(f); total++; }
            if ((u32)(a + l) > max_phys || (a + l) >= 0x100000000ull) max_phys = (u32)(a + l);
        }
        p += e->size + 4;
    }

    /* Take back what we must never hand out. */
    for (u32 f = 0; f < 0x100000 / FRAME_SIZE; f++) if (!is_used(f)) { set_used(f); total--; }   /* first MiB */
    u32 kend = ((u32)kernel_end + FRAME_SIZE - 1) / FRAME_SIZE;
    for (u32 f = 0x100000 / FRAME_SIZE; f < kend; f++) if (!is_used(f)) { set_used(f); total--; } /* kernel image + bitmap */

    free_count = total;
    search_from = kend;
}

u32 pmm_alloc_frame(void)
{
    for (u32 n = 0; n < MAX_FRAMES; n++) {
        u32 f = (search_from + n) % MAX_FRAMES;
        if (!is_used(f)) {
            set_used(f);
            free_count--;
            search_from = f + 1;
            return f * FRAME_SIZE;
        }
    }
    return 0;
}

void pmm_free_frame(u32 phys)
{
    u32 f = phys / FRAME_SIZE;
    if (phys % FRAME_SIZE || !is_used(f)) panic("pmm: bad or double free");
    set_free(f);
    free_count++;
    if (f < search_from) search_from = f;
}

u32 pmm_free_frames(void)  { return free_count; }
u32 pmm_total_frames(void) { return total; }
u32 pmm_max_phys(void)     { return max_phys; }

/* DMA hardware addresses memory by PHYSICAL address and needs one contiguous block. Frames are
 * identity-mapped here, so the returned address is also a usable kernel pointer. */
u32 pmm_alloc_contig(u32 n)
{
    u32 run = 0;
    for (u32 f = 0x100000 / FRAME_SIZE; f < MAX_FRAMES; f++) {
        run = is_used(f) ? 0 : run + 1;
        if (run == n) {
            u32 first = f + 1 - n;
            for (u32 i = first; i <= f; i++) set_used(i);
            free_count -= n;
            return first * FRAME_SIZE;
        }
    }
    return 0;
}
