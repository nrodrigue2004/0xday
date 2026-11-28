#pragma once
#include "types.h"
#define USER_BASE   0x40000000u      /* user code and data live here */
#define USER_STACK  0x4FFFF000u      /* one page, stack grows down from USER_STACK + 4096 */
#define USER_LIMIT  0x50000000u
int  user_run(const u8 *blob, u32 len, const char *name);   /* start a user program; returns when it ends */
void user_exit(int code) __attribute__((noreturn));
void user_kill(void)     __attribute__((noreturn));
