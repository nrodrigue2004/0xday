#pragma once
#include "types.h"

/* A test-and-set spinlock. xchg with a memory operand is implicitly locked on x86: it is one
 * atomic read-modify-write across all CPUs. `pause` tells the CPU this is a spin loop. */
typedef struct { volatile u32 v; } spinlock_t;

static inline void spin_lock(spinlock_t *l)
{
    for (;;) {
        u32 old = 1;
        __asm__ volatile ("xchgl %0, %1" : "+r"(old), "+m"(l->v) : : "memory");
        if (!old) return;
        while (l->v) __asm__ volatile ("pause");     /* spin on a plain read: no bus traffic while waiting */
    }
}
static inline void spin_unlock(spinlock_t *l) { __asm__ volatile ("" ::: "memory"); l->v = 0; }
