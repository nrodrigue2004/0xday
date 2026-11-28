#include "ulib.h"

int main(int argc, char **argv)
{
    if (argc < 2) { puts("usage: ping a.b.c.d\n"); return 2; }
    u32 ip = parse_ip(argv[1]);
    if (!ip) { puts("ping: bad address\n"); return 2; }
    int ok = 0;
    for (int i = 1; i <= 4; i++) {
        int ms = ping_ip(ip);
        puts("reply "); putu((u32)i); puts(": ");
        if (ms < 0) puts("timeout\n"); else { putu((u32)ms); puts(" ms\n"); ok++; }
        sleep_ticks(50);
    }
    return ok ? 0 : 1;
}
