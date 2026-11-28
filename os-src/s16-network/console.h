#pragma once
#include "types.h"
int  console_read(void *buf, u32 n);      /* line-buffered input from keyboard and serial; blocks; 0 = EOF (Ctrl-D) */
