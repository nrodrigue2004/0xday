#pragma once
#include "types.h"
struct file;
#define USER_BASE   0x40000000u
#define USER_STACK  0x4FFFF000u      /* one page, stack grows down from USER_STACK + 4096 */
#define USER_LIMIT  0x50000000u
/* Start /path from the filesystem as a new process. Returns its pid, or 0 if it could not be started. */
u32  proc_spawn(const char *path, int argc, char argv[][64], struct file *in, struct file *out, struct file *err);
int  proc_wait(u32 pid);             /* blocks until pid exits; returns its exit code (-1 if unknown) */
int  proc_alive(void);               /* how many user processes are still running */
void user_exit(int code) __attribute__((noreturn));
void user_kill(void)     __attribute__((noreturn));
