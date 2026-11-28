#pragma once
#include "cpu.h"
#define SYS_EXIT    0
#define SYS_WRITE   1
#define SYS_GETPID  2
#define SYS_SLEEP   3
#define SYS_YIELD   4
#define SYS_OPEN    5
#define SYS_CLOSE   6
#define SYS_READ    7
#define SYS_READDIR 8
#define SYS_STAT    9
#define SYS_MKDIR   10
#define SYS_UNLINK  11
#define SYS_SPAWN   12
#define SYS_WAIT    13
#define SYS_PIPE    14
#define SYS_CHDIR   15
#define SYS_GETCWD  16
#define SYS_POWEROFF 17
#define SYS_CONNECT 18
#define SYS_PING    19
void syscall_dispatch(struct regs *r);
