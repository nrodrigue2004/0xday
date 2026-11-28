#pragma once
#include "types.h"
void console_init(void);
void console_putc(char c);
void printk(const char *fmt, ...);   /* %c %s %d %u %x (32-bit) %lx %lu (64-bit) %p (64-bit pointer) %%, with 0 and width */
void panic(const char *msg) __attribute__((noreturn));
