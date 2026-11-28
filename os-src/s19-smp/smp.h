#pragma once
#include "types.h"
#define MAX_CPUS 8
struct percpu {
    u32 apic_id;
    u32 started;        /* set by the CPU itself when it reaches C */
    u32 loops;          /* work counter */
};
extern struct percpu cpus[MAX_CPUS];
extern int ncpus;
extern u32 bsp_id;

int  acpi_find_cpus(void);          /* fills cpus[].apic_id from the MADT, returns the count */
void lapic_init(void);
u32  lapic_id(void);
int  cpu_index(void);               /* which slot of cpus[] is the calling CPU */
void smp_start_aps(void);
u32 lapic_phys_addr(void);
