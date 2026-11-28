#include "ulib.h"

int main(int argc, char **argv)
{
    puts("hello from pid "); putu((u32)getpid()); puts(", args:");
    for (int i = 0; i < argc; i++) { puts(" ["); puts(argv[i]); puts("]"); }
    puts("\n");
    return argc;
}
