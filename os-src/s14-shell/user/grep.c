#include "ulib.h"

/* grep pattern [file]: print the lines that contain pattern (plain substring, no regex). */
static int contains(const char *s, u32 sl, const char *p, u32 pl)
{
    for (u32 i = 0; i + pl <= sl; i++) {
        u32 k = 0;
        while (k < pl && s[i + k] == p[k]) k++;
        if (k == pl) return 1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 2) { puts("usage: grep pattern [file]\n"); return 2; }
    int fd = 0;
    if (argc > 2) { fd = open(argv[2], O_RDONLY); if (fd < 0) { puts("grep: cannot open\n"); return 2; } }
    char chunk[128], line[256]; u32 ll = 0; int n, found = 0;
    u32 pl = strlen(argv[1]);
    while ((n = read(fd, chunk, sizeof chunk)) > 0) {
        for (int i = 0; i < n; i++) {
            if (chunk[i] != '\n' && ll < sizeof line - 1) { line[ll++] = chunk[i]; continue; }
            if (contains(line, ll, argv[1], pl)) { write(1, line, ll); puts("\n"); found = 1; }
            ll = 0;
        }
    }
    if (ll && contains(line, ll, argv[1], pl)) { write(1, line, ll); puts("\n"); found = 1; }
    return found ? 0 : 1;
}
