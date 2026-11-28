#include "ulib.h"

/* http a.b.c.d port /path : a bare-bones HTTP/1.0 GET over a TCP socket. */
int main(int argc, char **argv)
{
    if (argc < 4) { puts("usage: http a.b.c.d port /path\n"); return 2; }
    u32 ip = parse_ip(argv[1]), port = 0;
    for (const char *p = argv[2]; *p >= '0' && *p <= '9'; p++) port = port * 10 + (u32)(*p - '0');
    int fd = connect(ip, port);
    if (fd < 0) { puts("http: connect failed\n"); return 1; }
    char req[160]; u32 n = 0;
    const char *a = "GET ", *b = " HTTP/1.0\r\nHost: 0xday\r\n\r\n";
    for (u32 i = 0; a[i]; i++) req[n++] = a[i];
    for (u32 i = 0; argv[3][i] && n < 120; i++) req[n++] = argv[3][i];
    for (u32 i = 0; b[i]; i++) req[n++] = b[i];
    write(fd, req, n);
    char buf[512]; int r;
    while ((r = read(fd, buf, sizeof buf)) > 0) write(1, buf, (u32)r);
    close(fd);
    return r < 0 ? 1 : 0;
}
