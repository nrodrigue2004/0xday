#include "printk.h"
#include "vga.h"
#include "serial.h"
#include <stdarg.h>

void console_init(void) { serial_init(); vga_init(); }
void console_putc(char c) { vga_putc(c); if (c == '\n') serial_putc('\r'); serial_putc(c); }
static void puts_(const char *s) { while (*s) console_putc(*s++); }

static void put_num(u64 v, u64 base, int width, char pad, int neg)
{
    char tmp[66]; int n = 0;
    do { tmp[n++] = "0123456789abcdef"[v % base]; v /= base; } while (v);
    if (neg) { if (pad == '0') { console_putc('-'); width--; } else tmp[n++] = '-'; }
    for (int i = n; i < width; i++) console_putc(pad);
    while (n) console_putc(tmp[--n]);
}

void printk(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    for (; *fmt; fmt++) {
        if (*fmt != '%') { console_putc(*fmt); continue; }
        fmt++;
        char pad = ' '; int width = 0, lng = 0;
        if (*fmt == '0') { pad = '0'; fmt++; }
        while (*fmt >= '0' && *fmt <= '9') width = width * 10 + (*fmt++ - '0');
        if (*fmt == 'l') { lng = 1; fmt++; }
        switch (*fmt) {
        case 'c': console_putc((char)va_arg(ap, int)); break;
        case 's': { const char *s = va_arg(ap, const char *); puts_(s ? s : "(null)"); break; }
        case 'd': { i64 v = lng ? va_arg(ap, i64) : va_arg(ap, i32);
                    if (v < 0) put_num(0 - (u64)v, 10, width, pad, 1); else put_num((u64)v, 10, width, pad, 0); break; }
        case 'u': put_num(lng ? va_arg(ap, u64) : va_arg(ap, u32), 10, width, pad, 0); break;
        case 'x': put_num(lng ? va_arg(ap, u64) : va_arg(ap, u32), 16, width, pad, 0); break;
        case 'p': puts_("0x"); put_num((u64)va_arg(ap, void *), 16, 16, '0', 0); break;
        case '%': console_putc('%'); break;
        case 0:   va_end(ap); return;
        default:  console_putc('%'); console_putc(*fmt); break;
        }
    }
    va_end(ap);
}

void panic(const char *msg)
{
    __asm__ volatile ("cli");
    vga_color(VGA_WHITE, VGA_RED);
    printk("\n*** KERNEL PANIC: %s\n", msg);
    for (;;) __asm__ volatile ("hlt");
}
