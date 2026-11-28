#include "keyboard.h"
#include "idt.h"
#include "pic.h"
#include "io.h"
#include "cpu.h"

/* PS/2 keyboard, scancode set 1. Port 0x60 holds the scancode, IRQ1 fires per byte.
 * Bit 7 set means key release. */
static const char map[128] = {
    0, 27, '1','2','3','4','5','6','7','8','9','0','-','=', '\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0, 'a','s','d','f','g','h','j','k','l',';','\'','`',
    0, '\\','z','x','c','v','b','n','m',',','.','/', 0, '*', 0, ' '
};
static const char smap[128] = {
    0, 27, '!','@','#','$','%','^','&','*','(',')','_','+', '\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
    0, 'A','S','D','F','G','H','J','K','L',':','"','~',
    0, '|','Z','X','C','V','B','N','M','<','>','?', 0, '*', 0, ' '
};

#define BUF 64
static volatile char buf[BUF];
static volatile u32 head, tail;      /* head: written by the IRQ, tail: read by kb_getc */
static int shift, caps;

static void push(char c)
{
    u32 n = (head + 1) % BUF;
    if (n != tail) { buf[head] = c; head = n; }   /* drop on overflow */
}

static void on_key(struct regs *r)
{
    (void)r;
    u8 sc = inb(0x60);
    if (sc & 0x80) {                              /* release */
        if ((sc & 0x7F) == 0x2A || (sc & 0x7F) == 0x36) shift = 0;
        return;
    }
    if (sc == 0x2A || sc == 0x36) { shift = 1; return; }
    if (sc == 0x3A) { caps = !caps; return; }
    if (sc >= 128) return;
    char c = shift ? smap[sc] : map[sc];
    if (caps && c >= 'a' && c <= 'z') c -= 32;
    else if (caps && c >= 'A' && c <= 'Z' && shift) c += 32;
    if (c) push(c);
}

void keyboard_init(void) { irq_install(1, on_key); pic_unmask(1); }

int kb_getc(void)
{
    if (head == tail) return -1;
    char c = buf[tail];
    tail = (tail + 1) % BUF;
    return (u8)c;
}

char kb_getc_wait(void)
{
    int c;
    /* Interrupts are enabled, so hlt wakes on the next IRQ. Check, then hlt, with IF set:
     * sti;hlt is atomic enough (the CPU delays interrupts one instruction after sti). */
    while ((c = kb_getc()) < 0) { cli(); if (head == tail) { sti(); hlt(); } else sti(); }
    return (char)c;
}
