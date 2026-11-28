#include "idt.h"
#include "gdt.h"
#include "printk.h"
#include "pic.h"
#include "task.h"
#include "syscall.h"
#include "user.h"

struct idt_entry {
    u16 base_low, sel;
    u8  zero, flags;
    u16 base_high;
} __attribute__((packed));
struct idt_ptr { u16 limit; u32 base; } __attribute__((packed));

static struct idt_entry idt[256];
static struct idt_ptr   ip;
static isr_fn irq_handlers[16];

extern void idt_load(u32 ptr);        /* arch.asm */
extern u32  isr_table[48];
extern void isr128(void);            /* arch.asm: addresses of the 48 stubs */

static void set_gate(int n, u32 handler, u8 flags)
{
    idt[n].base_low  = handler & 0xFFFF;
    idt[n].base_high = handler >> 16;
    idt[n].sel       = SEL_KCODE;
    idt[n].zero      = 0;
    idt[n].flags     = flags;         /* 0x8E: present, ring 0, 32-bit interrupt gate (clears IF on entry) */
}

void idt_init(void)
{
    ip.limit = sizeof(idt) - 1;
    ip.base  = (u32)&idt;
    for (int i = 0; i < 48; i++) set_gate(i, isr_table[i], 0x8E);
    set_gate(128, (u32)isr128, 0xEE);   /* 0xEE: DPL 3, so ring 3 may execute int 0x80. The ONLY such gate. */
    idt_load((u32)&ip);
}

void irq_install(int irq, isr_fn fn) { irq_handlers[irq] = fn; }

static const char *exc_name[32] = {
    "divide error", "debug", "NMI", "breakpoint", "overflow", "bound range exceeded",
    "invalid opcode", "device not available", "double fault", "coprocessor segment overrun",
    "invalid TSS", "segment not present", "stack-segment fault", "general protection fault",
    "page fault", "reserved", "x87 FPU error", "alignment check", "machine check",
    "SIMD FP exception", "virtualization", "control protection", "reserved", "reserved",
    "reserved", "reserved", "reserved", "reserved", "reserved", "reserved", "security", "reserved"
};

static void dump(struct regs *r)
{
    printk("  eip=%08x cs=%04x eflags=%08x err=%x\n", r->eip, r->cs, r->eflags, r->err_code);
    printk("  eax=%08x ebx=%08x ecx=%08x edx=%08x\n", r->eax, r->ebx, r->ecx, r->edx);
    printk("  esi=%08x edi=%08x ebp=%08x\n", r->esi, r->edi, r->ebp);
}

/* Called from isr_common in arch.asm with a pointer to the saved registers. */
void isr_handler(struct regs *r)
{
    if (r->int_no == 128) { syscall_dispatch(r); return; }
    if (r->int_no < 32) {
        if (r->int_no == 3) {                          /* breakpoint: report and carry on */
            printk("[#BP] breakpoint at %08x\n", r->eip);
            return;
        }
        printk("\nEXCEPTION %u: %s\n", r->int_no, exc_name[r->int_no]);
        dump(r);
        int from_user = (r->cs & 3) == 3;
        if (r->int_no == 14) {
            u32 e = r->err_code;
            printk("  cr2=%08x: %s %s while %s%s\n", read_cr2(),
                   (e & 4) ? "user" : "kernel", (e & 2) ? "write" : "read",
                   (e & 1) ? "page present (protection violation)" : "page not present",
                   (e & 16) ? ", instruction fetch" : "");
        }
        if (from_user) { printk("  -> fault came from ring 3: killing the process, the kernel lives\n"); user_kill(); }
        panic(exc_name[r->int_no]);
    }
    int irq = (int)r->int_no - 32;
    pic_eoi(irq);        /* acknowledge BEFORE the handler: the timer handler may switch tasks and not return for a while */
    if (irq_handlers[irq]) irq_handlers[irq](r);
}
