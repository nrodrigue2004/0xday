#include "smp.h"
#include "printk.h"
#include "string.h"
#include "timer.h"
#include "idt.h"
#include "cpu.h"
#include "spinlock.h"

extern u32 lapic_phys;
extern char _binary_trampoline_bin_start[], _binary_trampoline_bin_end[];
u32 bsp_id;

/* ---- local APIC registers (memory-mapped, one set per CPU, same address on every CPU) ---- */
#define LAPIC_ID   0x20
#define LAPIC_SVR  0xF0
#define LAPIC_ICRL 0x300
#define LAPIC_ICRH 0x310
static inline volatile u32 *lapic(u32 reg) { return (volatile u32 *)(lapic_phys + reg); }

u32 lapic_id(void) { return *lapic(LAPIC_ID) >> 24; }
void lapic_init(void) { *lapic(LAPIC_SVR) = 0x100 | 0xFF; }     /* bit 8: enable APIC; vector 0xFF for spurious interrupts */

int cpu_index(void)
{
    u32 id = lapic_id();
    for (int i = 0; i < ncpus; i++) if (cpus[i].apic_id == id) return i;
    return -1;
}

static void icr_send(u32 target, u32 low)
{
    *lapic(LAPIC_ICRH) = target << 24;
    *lapic(LAPIC_ICRL) = low;
    while (*lapic(LAPIC_ICRL) & (1 << 12)) __asm__ volatile ("pause");   /* delivery status: wait until it was accepted */
}

#define AP_STACK_SIZE 8192
static u8 ap_stacks[MAX_CPUS][AP_STACK_SIZE] __attribute__((aligned(16)));

/* First C code an application processor runs. Interrupts are off and there is no printk here:
 * VGA and serial have no locking yet, so the AP only reports through memory. */
void ap_main(void)
{
    idt_load_ap();
    lapic_init();
    int me = cpu_index();
    cpus[me].started = 1;
    extern void ap_work(void);
    ap_work();
    for (;;) hlt();
}

void smp_start_aps(void)
{
    u32 n = (u32)(_binary_trampoline_bin_end - _binary_trampoline_bin_start);
    memcpy((void *)0x8000, _binary_trampoline_bin_start, n);          /* the trampoline lives below 1 MiB */
    for (int i = 0; i < ncpus; i++) {
        if (cpus[i].apic_id == bsp_id) { cpus[i].started = 1; continue; }
        *(volatile u32 *)0x8F00 = (u32)&ap_stacks[i][AP_STACK_SIZE];
        *(volatile u32 *)0x8F04 = (u32)ap_main;
        icr_send(cpus[i].apic_id, 0x4500);                            /* INIT, assert: reset the CPU and halt it */
        timer_sleep(2);                                               /* the spec wants 10 ms; 20 ms here */
        icr_send(cpus[i].apic_id, 0x4600 | 0x08);                     /* SIPI: start at vector 0x08 = 0x8000 */
        u32 t0 = timer_ticks();
        while (!cpus[i].started && timer_ticks() - t0 < 100) __asm__ volatile ("pause");
        if (!cpus[i].started) {                                       /* Intel says send the SIPI twice */
            icr_send(cpus[i].apic_id, 0x4600 | 0x08);
            t0 = timer_ticks();
            while (!cpus[i].started && timer_ticks() - t0 < 100) __asm__ volatile ("pause");
        }
        printk("cpu %d (apic id %u): %s\n", i, cpus[i].apic_id, cpus[i].started ? "started" : "DID NOT START");
    }
}
