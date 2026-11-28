#include "ulib.h"
int main(int argc, char **argv)
{
    int bad = 0;
    for (int i = 1; i < argc; i++) if (unlink(argv[i])) { puts("rm: cannot remove "); puts(argv[i]); puts("\n"); bad = 1; }
    return bad;
}
