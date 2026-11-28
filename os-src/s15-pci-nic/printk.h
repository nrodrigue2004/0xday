#pragma once
#include "types.h"
void console_init(void);
void console_putc(char c);              /* goes to VGA and serial */
void printk(const char *fmt, ...);      /* %c %s %d %u %x %p %% with optional 0 and width, e.g. %08x */
void panic(const char *msg) __attribute__((noreturn));
