#pragma once
#include "types.h"
#define TIMER_HZ 100
void timer_init(void);
u32  timer_ticks(void);
void timer_sleep(u32 ticks);   /* halts the CPU between interrupts */
