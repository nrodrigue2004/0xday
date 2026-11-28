#include "ulib.h"
/* attack N [bytes]: ask the kernel to do something unsafe, to see which defences stop it.
 *   1  the kernel writes to its own read-only data
 *   2  stack buffer overflow in a kernel function; `bytes` of 'A' go into a 16-byte buffer
 *   3  the kernel is tricked into running a function that lives in user memory */
static void evil(void) { }

int main(int argc, char **argv)
{
    if (argc < 2) { puts("usage: attack 1 | attack 2 [bytes] | attack 3\n"); return 1; }
    int t = (int)atou(argv[1]);
    static char payload[256];
    for (int i = 0; i < 256; i++) payload[i] = 'A';
    if (t == 2) {
        u32 n = argc > 2 ? atou(argv[2]) : 64;
        puts("attack 2: sending "); putu(n); puts(" bytes\n");
        puti(harden(2, payload, n)); puts(" returned to user mode\n");
    } else if (t == 3) {
        puti(harden(3, (void *)evil, 0)); puts(" returned to user mode\n");
    } else {
        puti(harden(t, 0, 0)); puts(" returned to user mode\n");
    }
    return 0;
}
