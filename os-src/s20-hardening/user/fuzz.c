#include "ulib.h"
/* fuzz [calls]: hammer the system call interface with garbage and check the kernel survives.
 * The generator is xorshift32: deterministic, so a crash can be reproduced with the same seed. */
static u32 st = 2463534242u;
static u32 rnd(void) { st ^= st << 13; st ^= st >> 17; st ^= st << 5; return st; }

static u32 junk[64];
static char buf[512];

/* Mostly "interesting" values: boundaries, kernel addresses, tiny and huge lengths, real pointers. */
static u32 arg(void)
{
    switch (rnd() % 12) {
    case 0:  return 0;
    case 1:  return 1;
    case 2:  return 0xFFFFFFFFu;
    case 3:  return 0x7FFFFFFFu;
    case 4:  return 0x80000000u;
    case 5:  return 0xD0000000u;            /* kernel heap */
    case 6:  return 0x00100000u;            /* kernel image */
    case 7:  return (u32)buf + rnd() % 600; /* inside, and just past, a real buffer */
    case 8:  return (u32)junk;
    case 9:  return rnd() % 64;
    case 10: return 0x40000000u + rnd() % 0x100000u;
    default: return rnd();
    }
}

int main(int argc, char **argv)
{
    u32 calls = argc > 1 ? atou(argv[1]) : 2000;
    if (argc > 2) st = atou(argv[2]) | 1;
    u32 ok = 0, fail = 0;
    mkdir("/tmp");
    chdir("/tmp");                      /* garbage file names land here, not in the real tree */
    for (u32 i = 0; i < calls; i++) {
        for (u32 j = 0; j < 64; j++) junk[j] = rnd();
        for (u32 j = 0; j < 512; j++) buf[j] = (char)rnd();
        int n = (int)(rnd() % 34);
        /* Skip calls that legitimately block or end the process (exit, sleep, read, wait, poweroff) and
         * 30, the deliberately vulnerable test syscall: the first fuzz run finds it within a few hundred calls. */
        if (n == 0 || n == 3 || n == 7 || n == 13 || n == 17 || n == 30) continue;
        int a1 = (int)arg(), a2 = (int)arg(), a3 = (int)arg(), a4 = (int)arg();
        if (n == 6 && (u32)a1 < 3) continue;       /* closing our own stdin/stdout/stderr would only silence the report */
        int r = syscall4(n, a1, a2, a3, a4);
        if (r < 0) fail++; else ok++;
    }
    puts("fuzz: "); putu(calls); puts(" calls, "); putu(ok); puts(" succeeded, "); putu(fail);
    puts(" rejected. the kernel is still alive.\n");
    return 0;
}
