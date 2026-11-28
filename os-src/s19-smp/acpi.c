#include "smp.h"
#include "printk.h"
#include "string.h"

struct rsdp { char sig[8]; u8 sum; char oem[6]; u8 rev; u32 rsdt; } __attribute__((packed));
struct sdt  { char sig[4]; u32 len; u8 rev, sum; char oem[6], oemtab[8]; u32 oemrev, creator, creatorrev; } __attribute__((packed));

u32 lapic_phys = 0xFEE00000;
u32 lapic_phys_addr(void) { return lapic_phys; }
struct percpu cpus[MAX_CPUS];
int ncpus;

static int checksum_ok(const void *p, u32 n)
{
    u8 s = 0;
    for (u32 i = 0; i < n; i++) s += ((const u8 *)p)[i];
    return s == 0;
}

static struct rsdp *find_rsdp(void)
{
    /* The RSDP sits on a 16-byte boundary in the BIOS ROM area (or the EBDA, not scanned here). */
    for (u32 a = 0xE0000; a < 0x100000; a += 16)
        if (!memcmp((void *)a, "RSD PTR ", 8) && checksum_ok((void *)a, 20)) return (struct rsdp *)a;
    return 0;
}

int acpi_find_cpus(void)
{
    struct rsdp *r = find_rsdp();
    if (!r) { printk("acpi: no RSDP\n"); return 0; }
    struct sdt *rsdt = (struct sdt *)r->rsdt;
    printk("acpi: RSDP at %p, rev %u, RSDT at %p (%u tables)\n", (void *)r, r->rev, (void *)rsdt, (rsdt->len - 36) / 4);
    u32 *ent = (u32 *)((u8 *)rsdt + 36);
    for (u32 i = 0; i < (rsdt->len - 36) / 4; i++) {
        struct sdt *t = (struct sdt *)ent[i];
        printk("  table %c%c%c%c at %p, %u bytes\n", t->sig[0], t->sig[1], t->sig[2], t->sig[3], (void *)t, t->len);
        if (memcmp(t->sig, "APIC", 4) || !checksum_ok(t, t->len)) continue;
        lapic_phys = *(u32 *)((u8 *)t + 36);
        u8 *p = (u8 *)t + 44, *end = (u8 *)t + t->len;
        while (p + 2 <= end && p[1]) {
            if (p[0] == 0 && (*(u32 *)(p + 4) & 1) && ncpus < MAX_CPUS)       /* type 0: processor local APIC, enabled */
                cpus[ncpus++].apic_id = p[3];
            p += p[1];
        }
    }
    return ncpus;
}
