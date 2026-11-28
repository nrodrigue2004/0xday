#pragma once
/* A tiny user-space "libc": system call wrappers and a few helpers. No kernel headers needed. */
typedef unsigned int u32;
#define NULL ((void *)0)
#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR   2
#define O_CREAT  0x40
#define O_TRUNC  0x200
#define O_APPEND 0x400
struct stat { u32 type, size, ino; };

static inline int syscall4(int n, int a, int b, int c, int d)
{
    int r;
    __asm__ volatile ("int $0x80" : "=a"(r) : "a"(n), "b"(a), "c"(b), "d"(c), "S"(d) : "memory");
    return r;
}
static inline void exit(int code)              { syscall4(0, code, 0, 0, 0); for (;;) { } }
static inline int write(int fd, const void *b, u32 n) { return syscall4(1, fd, (int)b, (int)n, 0); }
static inline int getpid(void)                 { return syscall4(2, 0, 0, 0, 0); }
static inline void sleep_ticks(u32 t)          { syscall4(3, (int)t, 0, 0, 0); }
static inline int open(const char *p, int fl)  { return syscall4(5, (int)p, fl, 0, 0); }
static inline int close(int fd)                { return syscall4(6, fd, 0, 0, 0); }
static inline int read(int fd, void *b, u32 n) { return syscall4(7, fd, (int)b, (int)n, 0); }
static inline int readdir(const char *p, u32 i, char *name) { return syscall4(8, (int)p, (int)i, (int)name, 0); }
static inline int stat(const char *p, struct stat *s) { return syscall4(9, (int)p, (int)s, 0, 0); }
static inline int mkdir(const char *p)         { return syscall4(10, (int)p, 0, 0, 0); }
static inline int unlink(const char *p)        { return syscall4(11, (int)p, 0, 0, 0); }
static inline int spawn(const char *p, char **argv, int in, int out) { return syscall4(12, (int)p, (int)argv, in, out); }
static inline int wait(int pid)                { return syscall4(13, pid, 0, 0, 0); }
static inline int pipe(int fds[2])              { return syscall4(14, (int)fds, 0, 0, 0); }
static inline int chdir(const char *p)         { return syscall4(15, (int)p, 0, 0, 0); }
static inline int getcwd(char *b, u32 n)       { return syscall4(16, (int)b, (int)n, 0, 0); }
static inline void poweroff(void)              { syscall4(17, 0, 0, 0, 0); }
static inline int connect(u32 ip, u32 port)    { return syscall4(18, (int)ip, (int)port, 0, 0); }
static inline int ping_ip(u32 ip)              { return syscall4(19, (int)ip, 0, 0, 0); }
/* parse "a.b.c.d" into a host-order address; 0 on error */
static inline u32 parse_ip(const char *s)
{
    u32 ip = 0, v = 0; int dots = 0, digits = 0;
    for (;; s++) {
        if (*s >= '0' && *s <= '9') { v = v * 10 + (u32)(*s - '0'); digits++; if (v > 255) return 0; }
        else if (*s == '.' || !*s) { if (!digits) return 0; ip = ip << 8 | v; v = 0; digits = 0; if (*s == '.') dots++; else break; }
        else return 0;
    }
    return dots == 3 ? ip : 0;
}

static inline u32 strlen(const char *s) { u32 n = 0; while (s[n]) n++; return n; }
static inline int strcmp(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return (unsigned char)*a - (unsigned char)*b; }
static inline void puts(const char *s) { write(1, s, strlen(s)); }
static inline void putu(u32 v)
{
    char b[12]; int n = 0;
    do { b[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    char o[12]; for (int i = 0; i < n; i++) o[i] = b[n - 1 - i];
    write(1, o, (u32)n);
}
static inline void puti(int v) { if (v < 0) { puts("-"); putu((u32)-v); } else putu((u32)v); }
