#include "ulib.h"

int main(int argc, char **argv)
{
    char buf[512];
    int status = 0;
    for (int i = 1; i < argc; i++) {
        int fd = open(argv[i], O_RDONLY);
        if (fd < 0) { puts("cat: cannot open "); puts(argv[i]); puts("\n"); status = 1; continue; }
        int n;
        while ((n = read(fd, buf, sizeof buf)) > 0) write(1, buf, (u32)n);
        close(fd);
    }
    return status;
}
