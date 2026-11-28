#include "printk.h"
#include "vga.h"
#include "serial.h"

#include <stdarg.h>     /* compiler-provided header, works with -ffreestanding */

void console_init(void) { serial_init(); vga_init(); }

void console_putc(char c)
{
    vga_putc(c);
    if (c == '\n') serial_putc('\r');   /* serial terminals want CR+LF */
    serial_putc(c);
}

static void puts_(const char *s) { while (*s) console_putc(*s++); }

/* Print v in the given base, padded to `width` with `pad`. */
static void put_num(u32 v, u32 base, int width, char pad, int neg)
{
    char tmp[34]; int n = 0;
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
        char pad = ' '; int width = 0;
        if (*fmt == '0') { pad = '0'; fmt++; }
        while (*fmt >= '0' && *fmt <= '9') width = width * 10 + (*fmt++ - '0');
        switch (*fmt) {
        case 'c': console_putc((char)va_arg(ap, int)); break;
        case 's': { const char *s = va_arg(ap, const char *); puts_(s ? s : "(null)"); break; }
        case 'd': { i32 v = va_arg(ap, i32);
                    if (v < 0) put_num(0u - (u32)v, 10, width, pad, 1); else put_num((u32)v, 10, width, pad, 0); break; }
        case 'u': put_num(va_arg(ap, u32), 10, width, pad, 0); break;
        case 'x': put_num(va_arg(ap, u32), 16, width, pad, 0); break;
        case 'p': puts_("0x"); put_num((u32)va_arg(ap, void *), 16, 8, '0', 0); break;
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
