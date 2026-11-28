#include "harden.h"
#include "printk.h"
#include "string.h"
#include "vmm.h"
#include "task.h"

/* ---- stack canary ----
 * gcc -fstack-protector-strong puts the value of __stack_chk_guard between a function's local
 * arrays and its saved return address, and checks it before returning. A linear overflow has to
 * overwrite the canary to reach the return address; the check then catches it. */
u32 __stack_chk_guard = 0x000AFF0D;     /* the classic "terminator" value until real entropy exists */

void __attribute__((noreturn)) __stack_chk_fail(void)
{
    panic("stack smashing detected: a kernel stack buffer overflowed");
}

static inline u32 rdtsc32(void) { u32 lo, hi; __asm__ volatile ("rdtsc" : "=a"(lo), "=d"(hi)); return lo; }
static inline u32 read_cr4(void) { u32 v; __asm__ volatile ("mov %%cr4, %0" : "=r"(v)); return v; }
static inline void write_cr4(u32 v) { __asm__ volatile ("mov %0, %%cr4" : : "r"(v)); }

extern char text_start[], data_start[];

__attribute__((optimize("no-stack-protector")))
void harden_init(void)
{
#ifdef NO_HARDEN
    printk("hardening: OFF (built with HARDEN=0)\n");
    return;
#endif
    /* 1. Randomise the canary. The time stamp counter at boot is weak entropy; it is a start. A
     *    real kernel mixes in RDRAND, device timings and a boot-time seed. The low byte stays 0
     *    so a C string overflow (which stops at a NUL) cannot reproduce the canary. */
    __stack_chk_guard = (rdtsc32() * 2654435761u) & 0xFFFFFF00u;
    if (!__stack_chk_guard) __stack_chk_guard = 0x5A5A5A00u;

    /* 2. Kernel code and constants become read-only (CR0.WP was set in stage 7). */
    vmm_protect_ro((u32)text_start, (u32)data_start);

    /* 3. SMEP: ring 0 may not execute pages the user bit marks as user memory. */
    u32 a, b, c, d;
    __asm__ volatile ("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(0));
    int smep = 0;
    if (a >= 7) {
        __asm__ volatile ("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(7), "c"(0));
        if (b & (1u << 7)) { write_cr4(read_cr4() | (1u << 20)); smep = 1; }
    }
    printk("hardening: canary %x, text+rodata %p-%p read-only, SMEP %s\n", __stack_chk_guard,
           (void *)text_start, (void *)data_start, smep ? "on" : "not supported by this CPU (try -cpu max)");
}

/* ---- deliberately vulnerable kernel code, for the attack demos in the chapter ---- */
static const char probe[] = "this string lives in .rodata";

static __attribute__((noinline)) void vuln_copy(const char *src, u32 n)
{
    char buf[16];
    memcpy(buf, src, n);                /* BUG: n is not checked against sizeof buf */
    printk("vuln_copy: copied %u bytes into a 16-byte buffer, first byte %c\n", n, buf[0]);
}

int harden_test(struct regs *r)
{
    switch (r->ebx) {
    case 1:     /* a stray kernel write to read-only data */
        printk("test 1: writing to .rodata at %p\n", (void *)probe);
        *(volatile char *)probe = 'X';
        printk("test 1: write succeeded (protection is OFF)\n");
        return 0;
    case 2:     /* stack buffer overflow with attacker-controlled length and bytes */
        if (r->edx > 256 || !vmm_user_ok((pde_t *)task_current()->dir, r->ecx, r->edx)) return -1;
        vuln_copy((const char *)r->ecx, r->edx);
        printk("test 2: returned normally\n");
        return 0;
    case 3: {   /* "ret2usr": the kernel calls a function pointer an attacker supplied */
        void (*fn)(void) = (void (*)(void))r->ecx;
        printk("test 3: kernel is about to call %p (a user address) in ring 0\n", (void *)fn);
        fn();
        printk("test 3: user code ran in ring 0 (SMEP is OFF)\n");
        return 0;
    }
    }
    return -1;
}
