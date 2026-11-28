#pragma once
#include "cpu.h"
void harden_init(void);
int  harden_test(struct regs *r);       /* SYS_HARDEN: attack the kernel on purpose */
#define SYS_HARDEN 30
