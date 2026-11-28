#include "ulib.h"

int main(void)
{
    for (int i = 1; i <= 3; i++) {
        puts_("[count] "); putu((u32)i); puts_("\n");
        sleep_ticks(20);
    }
    return 7;
}
