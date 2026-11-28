#include "ulib.h"
/* elffuzz [rounds]: take /bin/hello, damage a few bytes, spawn the result. The ELF loader reads
 * attacker-controlled headers, so it must reject or survive every mutation. */
static u32 st = 88172645u;
static u32 rnd(void) { st ^= st << 13; st ^= st >> 17; st ^= st << 5; return st; }
static char img[16384];

int main(int argc, char **argv)
{
    u32 rounds = argc > 1 ? atou(argv[1]) : 60;
    int fd = open("/bin/hello", O_RDONLY);
    if (fd < 0) { puts("elffuzz: cannot open /bin/hello\n"); return 1; }
    int n = read(fd, img, sizeof img);
    close(fd);
    if (n <= 0) return 1;
    mkdir("/tmp");
    u32 loaded = 0, rejected = 0;
    for (u32 r = 0; r < rounds; r++) {
        static char copy[16384];
        for (int i = 0; i < n; i++) copy[i] = img[i];
        u32 flips = 1 + rnd() % 4;
        for (u32 k = 0; k < flips; k++) {
            u32 pos = (rnd() & 1) ? rnd() % 128 : rnd() % (u32)n;   /* the headers are in the first 128 bytes */
            copy[pos] = (char)rnd();
        }
        int o = open("/tmp/m", O_WRONLY | O_CREAT | O_TRUNC);
        if (o < 0) { puts("elffuzz: cannot create /tmp/m\n"); return 1; }
        write(o, copy, (u32)n);
        close(o);
        char *av[2] = { "m", 0 };
        int pid = spawn("/tmp/m", av, -1, -1);
        if (pid > 0) { wait(pid); loaded++; } else rejected++;
    }
    puts("elffuzz: "); putu(rounds); puts(" mutants, "); putu(loaded); puts(" ran, "); putu(rejected);
    puts(" rejected by the loader. the kernel is still alive.\n");
    unlink("/tmp/m");
    return 0;
}
