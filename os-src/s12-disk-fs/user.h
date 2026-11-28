#pragma once
#include "types.h"
#define USER_BASE   0x40000000u
#define USER_STACK  0x4FFFF000u      /* one page, stack grows down from USER_STACK + 4096 */
#define USER_LIMIT  0x50000000u
/* Start a process from an ELF image. Returns its pid, or 0 if the image was rejected. */
u32  proc_exec(const u8 *elf, u32 len, const char *name);
int  proc_alive(void);               /* how many user processes are still running */
void user_exit(int code) __attribute__((noreturn));
void user_kill(void)     __attribute__((noreturn));
