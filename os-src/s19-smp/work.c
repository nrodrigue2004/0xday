#include "smp.h"
#include "spinlock.h"

/* The shared counter test. Every CPU adds 1 to a shared counter ITERS times. If the additions
 * are atomic the final value is ncpus * ITERS. A plain read-modify-write loses updates when two
 * CPUs read the same value before either writes it back. */
#define ITERS 100000
volatile u32 phase;                       /* 0 idle, 1 unlocked run, 2 locked run */
volatile u32 done;
volatile u32 counter_racy, counter_locked;
spinlock_t lock;

void cpu_work(u32 p)
{
    if (p == 1) {
        for (int i = 0; i < ITERS; i++) { u32 t = counter_racy; counter_racy = t + 1; }
    } else {
        for (int i = 0; i < ITERS; i++) { spin_lock(&lock); counter_locked++; spin_unlock(&lock); }
    }
    __sync_fetch_and_add(&cpus[cpu_index()].loops, ITERS);
    __sync_fetch_and_add(&done, 1);       /* lock-prefixed add: this one MUST be atomic */
}

/* Each application processor waits for the BSP to announce a phase, runs it, and waits again. */
void ap_work(void)
{
    u32 seen = 0;
    for (;;) {
        while (phase == seen) __asm__ volatile ("pause");
        seen = phase;
        cpu_work(seen);
    }
}

void run_phase(u32 p)
{
    done = 0;
    phase = p;
    cpu_work(p);
    while (done < (u32)ncpus) __asm__ volatile ("pause");
}
