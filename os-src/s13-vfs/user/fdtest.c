#include "ulib.h"

int main(void)
{
    char buf[128];
    int n, fd;

    puts("== read an existing file\n");
    fd = open("/motd.txt", O_RDONLY);
    n = read(fd, buf, sizeof buf - 1);
    write(1, buf, (u32)n);
    close(fd);

    puts("== open a missing file: "); puti(open("/nope.txt", O_RDONLY)); puts(" (expect -1)\n");

    puts("== create, write, close, reopen, read\n");
    fd = open("/note.txt", O_CREAT | O_WRONLY | O_TRUNC);
    write(fd, "written by a user process\n", 26);
    write(fd, "second write continues at the offset\n", 37);
    close(fd);
    fd = open("/note.txt", O_RDONLY);
    n = read(fd, buf, sizeof buf - 1);
    write(1, buf, (u32)n);
    close(fd);

    puts("== write to a read-only descriptor: ");
    fd = open("/motd.txt", O_RDONLY);
    puti(write(fd, "x", 1)); puts(" (expect -1)\n");
    close(fd);

    puts("== bad pointer to read(): ");
    fd = open("/motd.txt", O_RDONLY);
    puti(read(fd, (void *)0x00100000, 16)); puts(" (expect -1)\n");
    close(fd);

    puts("== directory listing\n");
    char name[28];
    for (u32 i = 0; readdir("/", i, name) >= 0; i++) { puts("  "); puts(name); puts("\n"); }

    puts("== spawn /bin/cat /hello.txt and wait\n");
    char *args[] = { "cat", "/hello.txt", NULL };
    int pid = spawn("/bin/cat", args, -1, -1);
    puts("   spawned pid "); puti(pid); puts("\n");
    int code = wait(pid);
    puts("   cat exited with "); puti(code); puts("\n");

    puts("== spawn a program that does not exist: "); puti(spawn("/bin/nothing", args, -1, -1)); puts(" (expect 0)\n");
    return 0;
}
