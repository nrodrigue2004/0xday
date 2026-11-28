#pragma once
#include "types.h"
#include "cpu.h"
void idt_init(void);
typedef void (*isr_fn)(struct regs *);
void irq_install(int irq, isr_fn fn);   /* stage 5: register a handler for IRQ 0-15 */
void idt_load_ap(void);
