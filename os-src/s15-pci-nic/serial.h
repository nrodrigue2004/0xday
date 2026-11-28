#pragma once
#include "types.h"
void serial_init(void);
void serial_putc(char c);
int serial_getc(void);   /* next received byte or -1 */
