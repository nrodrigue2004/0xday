#include "types.h"
#include "printk.h"

/* A 64-bit IDT gate is 16 bytes: the handler address is split in three, there is an IST field
 * (a per-vector alternate stack, used to survive double faults), and no more segment-offset tricks. */
struct gate {
    u16 off_lo, sel;
    u8 ist, attr;
    u16 off_mid;
    u32 off_hi, zero;
} __attribute__((packed));
struct idtr { u16 limit; u64 base; } __attribute__((packed));

static struct gate idt[256];
extern u64 isr_table64[32];

void idt64_init(void)
{
    for (int i = 0; i < 32; i++) {
        u64 h = isr_table64[i];
        idt[i].off_lo = h & 0xFFFF; idt[i].off_mid = (h >> 16) & 0xFFFF; idt[i].off_hi = (u32)(h >> 32);
        idt[i].sel = 0x08;
        idt[i].attr = 0x8E;                      /* present, ring 0, 64-bit interrupt gate */
    }
    struct idtr r = { sizeof idt - 1, (u64)idt };
    __asm__ volatile ("lidt %0" : : "m"(r));
}

struct regs {
    u64 r15, r14, r13, r12, r11, r10, r9, r8, rdi, rsi, rbp, rdx, rcx, rbx, rax;
    u64 int_no, err_code, rip, cs, rflags, rsp, ss;
};

static const char *names[32] = {
    "divide error", "debug", "NMI", "breakpoint", "overflow", "bound range", "invalid opcode", "device not available",
    "double fault", "coprocessor overrun", "invalid TSS", "segment not present", "stack-segment fault",
    "general protection fault", "page fault", "reserved", "x87 error", "alignment check", "machine check",
    "SIMD error", "virtualization", "control protection", "r", "r", "r", "r", "r", "r", "r", "r", "security", "r"
};

void isr_handler64(struct regs *r)
{
    printk("\nEXCEPTION %lu: %s\n", r->int_no, names[r->int_no]);
    printk("  rip=%p  rsp=%p  rflags=%lx  err=%lx\n", (void *)r->rip, (void *)r->rsp, r->rflags, r->err_code);
    printk("  rax=%016lx rbx=%016lx rcx=%016lx rdx=%016lx\n", r->rax, r->rbx, r->rcx, r->rdx);
    if (r->int_no == 14) {
        u64 cr2; __asm__ volatile ("mov %%cr2, %0" : "=r"(cr2));
        u64 e = r->err_code;
        printk("  cr2=%p: %s %s, page %s%s\n", (void *)cr2, (e & 4) ? "user" : "kernel", (e & 2) ? "write" : "read",
               (e & 1) ? "present (protection violation)" : "not present",
               (e & 16) ? ", INSTRUCTION FETCH (the NX bit stopped it)" : "");
    }
    panic(names[r->int_no]);
}
