#include "pic.h"
#include "io.h"

#define PIC1 0x20   /* master: command, data = +1 */
#define PIC2 0xA0   /* slave */

/* Real-mode BIOS maps IRQ 0-7 to vectors 8-15, which collide with CPU exceptions
 * (8 = double fault). Remap them to 32-47. */
void pic_init(void)
{
    outb(PIC1, 0x11); outb(PIC2, 0x11);       /* ICW1: init, expect ICW4 */
    outb(PIC1 + 1, 0x20);                     /* ICW2: master vector offset 32 */
    outb(PIC2 + 1, 0x28);                     /* ICW2: slave vector offset 40 */
    outb(PIC1 + 1, 0x04);                     /* ICW3: slave on master's IRQ2 */
    outb(PIC2 + 1, 0x02);                     /* ICW3: slave identity */
    outb(PIC1 + 1, 0x01); outb(PIC2 + 1, 0x01); /* ICW4: 8086 mode */
    outb(PIC1 + 1, 0xFB);                     /* mask all but the cascade line (IRQ2) */
    outb(PIC2 + 1, 0xFF);
}

void pic_eoi(int irq)
{
    if (irq >= 8) outb(PIC2, 0x20);
    outb(PIC1, 0x20);
}

void pic_mask(int irq)
{
    u16 port = irq < 8 ? PIC1 + 1 : PIC2 + 1;
    outb(port, inb(port) | (1 << (irq & 7)));
}

void pic_unmask(int irq)
{
    u16 port = irq < 8 ? PIC1 + 1 : PIC2 + 1;
    outb(port, inb(port) & ~(1 << (irq & 7)));
}
