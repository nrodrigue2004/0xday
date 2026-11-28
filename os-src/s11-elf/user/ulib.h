#pragma once
/* A tiny user-space "libc": system call wrappers and a few helpers. No kernel headers needed. */
typedef unsigned int u32;
#define SYS_EXIT 0
#define SYS_WRITE 1
#define SYS_GETPID 2
#define SYS_SLEEP 3
#define SYS_YIELD 4

static inline int syscall3(int n, int a, int b, int c)
{
    int r;
    __asm__ volatile ("int $0x80" : "=a"(r) : "a"(n), "b"(a), "c"(b), "d"(c) : "memory");
    return r;
}
static inline int write(int fd, const void *buf, u32 len) { return syscall3(SYS_WRITE, fd, (int)buf, (int)len); }
static inline int getpid(void) { return syscall3(SYS_GETPID, 0, 0, 0); }
static inline void sleep_ticks(u32 t) { syscall3(SYS_SLEEP, (int)t, 0, 0); }
static inline u32 strlen_(const char *s) { u32 n = 0; while (s[n]) n++; return n; }
static inline void puts_(const char *s) { write(1, s, strlen_(s)); }
static inline void putu(u32 v)
{
    char b[12]; int n = 0;
    do { b[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    char o[12]; for (int i = 0; i < n; i++) o[i] = b[n - 1 - i];
    write(1, o, (u32)n);
}
