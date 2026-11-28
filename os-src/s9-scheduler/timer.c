#include "timer.h"
#include "idt.h"
#include "pic.h"
#include "io.h"
#include "cpu.h"
#include "task.h"

/* The 8253/8254 PIT: a 1,193,182 Hz oscillator with a programmable divisor.
 * Channel 0 is wired to IRQ0. Port 0x43 is the command register, 0x40 channel 0 data. */
static volatile u32 ticks;

static void on_tick(struct regs *r) { (void)r; ticks++; sched_tick(); }

void timer_init(void)
{
    u32 div = 1193182 / TIMER_HZ;
    outb(0x43, 0x36);                 /* channel 0, lobyte/hibyte, mode 3 (square wave) */
    outb(0x40, div & 0xFF);
    outb(0x40, (div >> 8) & 0xFF);
    irq_install(0, on_tick);
    pic_unmask(0);
}

u32 timer_ticks(void) { return ticks; }

void timer_sleep(u32 n)
{
    u32 end = ticks + n;
    while ((i32)(end - ticks) > 0) hlt();   /* signed difference survives wraparound */
}
