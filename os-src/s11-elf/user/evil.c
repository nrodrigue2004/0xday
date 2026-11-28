#include "ulib.h"

int main(void)
{
    puts_("[evil] passing the kernel a bad pointer...\n");
    int r = write(1, (void *)0x00100000, 64);       /* kernel memory: the syscall must refuse */
    puts_("[evil] write returned "); putu((u32)(r < 0 ? 1 : 0)); puts_(" (1 = refused)\n");
    puts_("[evil] now writing to kernel memory directly...\n");
    *(volatile int *)0x00100000 = 0xDEAD;            /* #PF: the kernel kills us */
    puts_("[evil] unreachable\n");
    return 0;
}
