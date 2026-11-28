#include "ulib.h"
int main(int argc, char **argv)
{
    int bad = 0;
    for (int i = 1; i < argc; i++) if (mkdir(argv[i])) { puts("mkdir: cannot create "); puts(argv[i]); puts("\n"); bad = 1; }
    return bad;
}
