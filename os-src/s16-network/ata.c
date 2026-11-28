#include "ata.h"
#include "io.h"
#include "printk.h"
#include "cpu.h"

/* ATA PIO on the primary bus, master drive, LBA28. "PIO" = the CPU moves every word through the
 * data port itself. Slow, but a handful of lines and it works on every emulator and old PC. */
#define DATA   0x1F0
#define ERR    0x1F1
#define COUNT  0x1F2
#define LBA0   0x1F3
#define LBA1   0x1F4
#define LBA2   0x1F5
#define DRIVE  0x1F6
#define STATUS 0x1F7        /* read: status. write: command */
#define CTRL   0x3F6

#define ST_ERR 0x01
#define ST_DRQ 0x08
#define ST_DF  0x20
#define ST_BSY 0x80

static inline void insw(u16 port, void *addr, u32 words)
{
    __asm__ volatile ("rep insw" : "+D"(addr), "+c"(words) : "d"(port) : "memory");
}
static inline void outsw(u16 port, const void *addr, u32 words)
{
    __asm__ volatile ("rep outsw" : "+S"(addr), "+c"(words) : "d"(port) : "memory");
}

static void delay400ns(void) { for (int i = 0; i < 4; i++) inb(CTRL); }   /* each alt-status read takes ~100 ns */

static int wait_ready(int need_drq)
{
    for (u32 i = 0; i < 1000000; i++) {
        u8 s = inb(STATUS);
        if (s & (ST_ERR | ST_DF)) return -1;
        if (!(s & ST_BSY) && (!need_drq || (s & ST_DRQ))) return 0;
    }
    return -1;                                     /* timeout */
}

static void setup(u32 lba, u32 count)
{
    outb(DRIVE, 0xE0 | ((lba >> 24) & 0x0F));      /* master, LBA mode, lba bits 24-27 */
    outb(COUNT, (u8)count);
    outb(LBA0, (u8)lba);
    outb(LBA1, (u8)(lba >> 8));
    outb(LBA2, (u8)(lba >> 16));
}

int ata_init(void)
{
    outb(CTRL, 0x02);                              /* nIEN: we poll, no IRQ 14 */
    outb(DRIVE, 0xA0);                             /* select master */
    delay400ns();
    if (inb(STATUS) == 0xFF) return 0;             /* floating bus: no drive */
    outb(COUNT, 0); outb(LBA0, 0); outb(LBA1, 0); outb(LBA2, 0);
    outb(STATUS, 0xEC);                            /* IDENTIFY */
    if (inb(STATUS) == 0) return 0;
    if (wait_ready(1)) return 0;
    u16 id[256];
    insw(DATA, id, 256);
    return (int)(id[60] | ((u32)id[61] << 16));    /* words 60-61: total LBA28 sectors */
}

int ata_read(u32 lba, u32 count, void *buf)
{
    u32 f = irq_save();                            /* the controller has ONE command in flight; keep tasks out */
    u16 *p = buf;
    for (u32 i = 0; i < count; i++, p += 256) {
        setup(lba + i, 1);
        outb(STATUS, 0x20);                        /* READ SECTORS */
        if (wait_ready(1)) { irq_restore(f); return -1; }
        insw(DATA, p, 256);
        delay400ns();
    }
    irq_restore(f);
    return 0;
}

int ata_write(u32 lba, u32 count, const void *buf)
{
    u32 f = irq_save();
    const u16 *p = buf;
    for (u32 i = 0; i < count; i++, p += 256) {
        setup(lba + i, 1);
        outb(STATUS, 0x30);                        /* WRITE SECTORS */
        if (wait_ready(1)) { irq_restore(f); return -1; }
        outsw(DATA, p, 256);
        outb(STATUS, 0xE7);                        /* CACHE FLUSH */
        if (wait_ready(0)) { irq_restore(f); return -1; }
    }
    irq_restore(f);
    return 0;
}
