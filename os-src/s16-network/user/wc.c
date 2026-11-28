#include "ulib.h"

/* wc [file]: lines, words, bytes of a file or of standard input. */
int main(int argc, char **argv)
{
    int fd = 0;
    if (argc > 1) { fd = open(argv[1], O_RDONLY); if (fd < 0) { puts("wc: cannot open\n"); return 1; } }
    char buf[256];
    u32 lines = 0, words = 0, bytes = 0; int in_word = 0, n;
    while ((n = read(fd, buf, sizeof buf)) > 0) {
        for (int i = 0; i < n; i++) {
            char c = buf[i];
            bytes++;
            if (c == '\n') lines++;
            if (c == ' ' || c == '\n' || c == '\t') in_word = 0;
            else if (!in_word) { in_word = 1; words++; }
        }
    }
    putu(lines); puts(" "); putu(words); puts(" "); putu(bytes); puts("\n");
    return 0;
}
