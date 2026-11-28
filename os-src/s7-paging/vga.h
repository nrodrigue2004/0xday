#pragma once
#include "types.h"
enum { VGA_BLACK, VGA_BLUE, VGA_GREEN, VGA_CYAN, VGA_RED, VGA_MAGENTA, VGA_BROWN, VGA_GREY,
       VGA_DGREY, VGA_LBLUE, VGA_LGREEN, VGA_LCYAN, VGA_LRED, VGA_LMAGENTA, VGA_YELLOW, VGA_WHITE };
void vga_init(void);
void vga_color(u8 fg, u8 bg);
void vga_putc(char c);
void vga_clear(void);
