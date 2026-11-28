#include "console.h"
#include "keyboard.h"
#include "serial.h"
#include "printk.h"
#include "task.h"

/* A minimal "cooked" terminal: characters are echoed as typed, Backspace edits, and read() only
 * returns once Enter is pressed, one line at a time. Input comes from the PS/2 keyboard and from
 * the serial port, so the shell works in the QEMU window and over `-serial stdio`. */
#define LINE 256
static char line[LINE];
static u32 len, pos;
static int eof;

static int next_char(void)
{
    for (;;) {
        int c = kb_getc();
        if (c < 0) c = serial_getc();
        if (c >= 0) return c;
        task_sleep(1);                         /* nothing typed: let other tasks run for 10 ms */
    }
}

int console_read(void *buf, u32 n)
{
    if (pos >= len) {                          /* need a new line */
        if (eof) { eof = 0; return 0; }
        len = pos = 0;
        for (;;) {
            int c = next_char();
            if (c == '\r') c = '\n';
            if (c == '\n') { console_putc('\n'); line[len++] = '\n'; break; }
            if (c == 4) { if (!len) return 0; eof = 1; break; }       /* Ctrl-D: EOF on an empty line */
            if (c == '\b' || c == 0x7F) {
                if (len) { len--; printk("\b \b"); }
                continue;
            }
            if (c >= 32 && c < 127 && len < LINE - 1) { line[len++] = (char)c; console_putc((char)c); }
        }
    }
    u32 k = 0;
    while (k < n && pos < len) ((char *)buf)[k++] = line[pos++];
    return (int)k;
}
