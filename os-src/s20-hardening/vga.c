#include "vga.h"
#include "io.h"

#define W 80
#define H 25
static volatile u16 *const buf = (volatile u16 *)0xB8000;
static int cx, cy;
static u8 attr = (VGA_BLACK << 4) | VGA_GREY;

void vga_color(u8 fg, u8 bg) { attr = (u8)((bg << 4) | fg); }

/* The hardware cursor lives in the CRT controller: index port 0x3D4, data port 0x3D5. */
static void cursor_update(void)
{
    u16 pos = (u16)(cy * W + cx);
    outb(0x3D4, 14); outb(0x3D5, (u8)(pos >> 8));
    outb(0x3D4, 15); outb(0x3D5, (u8)(pos & 0xFF));
}

void vga_clear(void)
{
    for (int i = 0; i < W * H; i++) buf[i] = (u16)((attr << 8) | ' ');
    cx = cy = 0;
    cursor_update();
}

void vga_init(void) { vga_clear(); }

static void scroll(void)
{
    for (int i = 0; i < W * (H - 1); i++) buf[i] = buf[i + W];   /* move rows up one */
    for (int i = W * (H - 1); i < W * H; i++) buf[i] = (u16)((attr << 8) | ' ');
    cy = H - 1;
}

void vga_putc(char c)
{
    if (c == '\n')      { cx = 0; cy++; }
    else if (c == '\r') { cx = 0; }
    else if (c == '\b') { if (cx) { cx--; buf[cy * W + cx] = (u16)((attr << 8) | ' '); } }
    else if (c == '\t') { cx = (cx + 8) & ~7; }
    else                { buf[cy * W + cx] = (u16)((attr << 8) | (u8)c); cx++; }
    if (cx >= W) { cx = 0; cy++; }
    if (cy >= H) scroll();
    cursor_update();
}
