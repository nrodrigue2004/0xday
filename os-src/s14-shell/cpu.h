#pragma once
#include "types.h"

/* What isr_common (arch.asm) leaves on the stack, lowest address first. */
struct regs {
    u32 ds;
    u32 edi, esi, ebp, esp_dummy, ebx, edx, ecx, eax;   /* pusha order */
    u32 int_no, err_code;                                /* pushed by the stub */
    u32 eip, cs, eflags;                                 /* pushed by the CPU */
    u32 useresp, ss;                                     /* only valid on a privilege change */
};

static inline void cli(void) { __asm__ volatile ("cli"); }
static inline void sti(void) { __asm__ volatile ("sti"); }
static inline void hlt(void) { __asm__ volatile ("hlt"); }
static inline u32 read_cr2(void) { u32 v; __asm__ volatile ("mov %%cr2, %0" : "=r"(v)); return v; }

/* Save the interrupt flag and disable interrupts; restore later. Nests correctly. */
static inline u32 irq_save(void)
{
    u32 f;
    __asm__ volatile ("pushf; pop %0; cli" : "=r"(f) : : "memory");
    return f;
}
static inline void irq_restore(u32 f) { __asm__ volatile ("push %0; popf" : : "r"(f) : "memory", "cc"); }
