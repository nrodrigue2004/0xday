#include "serial.h"
#include "io.h"

#define COM1 0x3F8   /* 16550 UART: data +0, int enable +1, FIFO +2, line ctl +3, modem ctl +4, line status +5 */

void serial_init(void)
{
    outb(COM1 + 1, 0x00);   /* no interrupts yet (stage 5 revisits this) */
    outb(COM1 + 3, 0x80);   /* DLAB on: expose the baud divisor */
    outb(COM1 + 0, 0x03);   /* divisor 3 -> 115200 / 3 = 38400 baud */
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);   /* 8 bits, no parity, 1 stop; DLAB off */
    outb(COM1 + 2, 0xC7);   /* enable and clear FIFOs */
    outb(COM1 + 4, 0x0B);   /* DTR, RTS, OUT2 */
}

void serial_putc(char c)
{
    while (!(inb(COM1 + 5) & 0x20)) { }   /* wait for transmit-holding-register empty */
    outb(COM1, (u8)c);
}

int serial_getc(void)
{
    if (inb(COM1 + 5) & 1) return inb(COM1);
    return -1;
}
