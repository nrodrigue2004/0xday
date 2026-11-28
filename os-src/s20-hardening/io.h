#pragma once
#include "types.h"
/* x86 port I/O: a separate 16-bit address space reached with in/out instructions. */
static inline void outb(u16 port, u8 val)
{
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}
static inline u8 inb(u16 port)
{
    u8 v;
    __asm__ volatile ("inb %1, %0" : "=a"(v) : "Nd"(port));
    return v;
}
static inline void outw(u16 port, u16 val) { __asm__ volatile ("outw %0, %1" : : "a"(val), "Nd"(port)); }
