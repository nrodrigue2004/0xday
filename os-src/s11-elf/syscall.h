#pragma once
#include "cpu.h"
#define SYS_EXIT   0
#define SYS_WRITE  1
#define SYS_GETPID 2
#define SYS_SLEEP  3
#define SYS_YIELD  4
void syscall_dispatch(struct regs *r);
