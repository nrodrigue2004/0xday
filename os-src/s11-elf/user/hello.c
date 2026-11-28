#include "ulib.h"

/* Every process has its own copy of this variable at the SAME virtual address. */
static int secret;

int main(void)
{
    int pid = getpid();
    secret = pid * 111;
    puts_("[hello] pid "); putu((u32)pid);
    puts_(", secret at 0x"); 
    u32 a = (u32)&secret; const char *hex = "0123456789abcdef";
    char buf[8]; for (int i = 0; i < 8; i++) buf[i] = hex[(a >> (28 - 4 * i)) & 15];
    write(1, buf, 8);
    puts_("\n");
    sleep_ticks(30);                        /* let the other processes run and write THEIR secret */
    puts_("[hello] pid "); putu((u32)pid);
    puts_(" still sees secret = "); putu((u32)secret); puts_("\n");
    return 0;
}
