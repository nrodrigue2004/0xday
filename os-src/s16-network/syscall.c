#include "syscall.h"
#include "task.h"
#include "printk.h"
#include "timer.h"
#include "user.h"
#include "vmm.h"
#include "file.h"
#include "string.h"
#include "io.h"
#include "net.h"

/* Convention: eax = number, ebx/ecx/edx/esi = args 1..4, result in eax (negative = error). */

#define UPDIR ((pde_t *)task_current()->dir)

static int user_range_ok(u32 p, u32 len) { return vmm_user_ok(UPDIR, p, len); }

/* Copy a NUL-terminated string from user space, one byte at a time, checking each page.
 * Returns the length, or -1 if the pointer is bad or the string is too long. */
static int copy_str(char *dst, u32 src, u32 max)
{
    for (u32 i = 0; i < max; i++) {
        if (!user_range_ok(src + i, 1)) return -1;
        dst[i] = *(const char *)(src + i);
        if (!dst[i]) return (int)i;
    }
    return -1;
}

/* Copy a path from user space and make it absolute using the process's working directory. */
static int get_path(char *dst, u32 src)
{
    char tmp[128];
    int n = copy_str(tmp, src, sizeof tmp);
    if (n < 0) return -1;
    if (tmp[0] == '/') { memcpy(dst, tmp, (u32)n + 1); return n; }
    const char *cwd = task_current()->cwd;
    u32 c = strlen(cwd), o = 0;
    if (c + 1 + (u32)n + 1 > 128) return -1;
    memcpy(dst, cwd, c); o = c;
    if (o > 1) dst[o++] = '/';
    memcpy(dst + o, tmp, (u32)n + 1);
    return 0;
}

static struct file *getfile(u32 fd) { return fd < NFD ? task_current()->fds[fd] : 0; }

static int fd_install(struct file *f)
{
    task_t *t = task_current();
    for (int i = 0; i < NFD; i++) if (!t->fds[i]) { t->fds[i] = f; return i; }
    return -1;
}

void syscall_dispatch(struct regs *r)
{
    char path[128];
    int ret = -1;
    switch (r->eax) {
    case SYS_EXIT:
        user_exit((int)r->ebx);
    case SYS_WRITE: {
        struct file *f = getfile(r->ebx);
        u32 buf = r->ecx, len = r->edx;
        if (f && len <= 65536 && user_range_ok(buf, len)) ret = file_write(f, (void *)buf, len);
        break;
    }
    case SYS_READ: {
        struct file *f = getfile(r->ebx);
        u32 buf = r->ecx, len = r->edx;
        if (f && len <= 65536 && user_range_ok(buf, len)) ret = file_read(f, (void *)buf, len);
        break;
    }
    case SYS_GETPID: ret = (int)task_current()->id; break;
    case SYS_SLEEP:  task_sleep(r->ebx); ret = 0; break;
    case SYS_YIELD:  task_yield(); ret = 0; break;
    case SYS_OPEN:
        if (get_path(path, r->ebx) >= 0) {
            struct file *f = file_open(path, (int)r->ecx);
            if (f) { ret = fd_install(f); if (ret < 0) file_close(f); }
        }
        break;
    case SYS_CLOSE: {
        struct file *f = getfile(r->ebx);
        if (f) { file_close(f); task_current()->fds[r->ebx] = 0; ret = 0; }
        break;
    }
    case SYS_READDIR:     /* (path, index, namebuf[28]) -> type (1 file, 2 dir) or -1 at the end */
        if (get_path(path, r->ebx) >= 0 && user_range_ok(r->edx, 28)) {
            int d = fs_lookup(path), type;
            if (d >= 0 && fs_readdir(d, r->ecx, (char *)r->edx, &type) == 0) ret = type;
        }
        break;
    case SYS_STAT:        /* (path, struct stat *) */
        if (get_path(path, r->ebx) >= 0 && user_range_ok(r->ecx, sizeof(struct stat))) {
            int i = fs_lookup(path);
            if (i >= 0) ret = fs_stat(i, (struct stat *)r->ecx);
        }
        break;
    case SYS_MKDIR:
        if (get_path(path, r->ebx) >= 0) ret = fs_create(path, T_DIR) >= 0 ? 0 : -1;
        break;
    case SYS_UNLINK:
        if (get_path(path, r->ebx) >= 0) ret = fs_unlink(path);
        break;
    case SYS_SPAWN: {     /* (path, argv, stdin_fd or -1, stdout_fd or -1) -> pid */
        static char argv[8][64];      /* syscalls run with interrupts off: no one else can touch this */
        int argc = 0;
        if (get_path(path, r->ebx) < 0) break;
        for (; argc < 8; argc++) {
            u32 pp = 0;
            if (!r->ecx || !user_range_ok(r->ecx + 4 * (u32)argc, 4)) break;
            pp = *(u32 *)(r->ecx + 4 * (u32)argc);
            if (!pp) break;
            if (copy_str(argv[argc], pp, 64) < 0) { argc = -1; break; }
        }
        if (argc < 0) break;
        task_t *t = task_current();
        struct file *in  = (int)r->edx >= 0 ? getfile(r->edx) : t->fds[0];
        struct file *out = (int)r->esi >= 0 ? getfile(r->esi) : t->fds[1];
        if (!in || !out) break;
        ret = (int)proc_spawn(path, argc, argv, in, out, t->fds[2]);
        break;
    }
    case SYS_WAIT: ret = proc_wait(r->ebx); break;
    case SYS_PIPE: {      /* (int fds[2]) */
        struct file *rd, *wr;
        if (!user_range_ok(r->ebx, 8) || file_pipe(&rd, &wr)) break;
        int a = fd_install(rd), b = a >= 0 ? fd_install(wr) : -1;
        if (a < 0 || b < 0) {
            if (a >= 0) task_current()->fds[a] = 0;
            file_close(rd); file_close(wr);
            break;
        }
        ((int *)r->ebx)[0] = a; ((int *)r->ebx)[1] = b;
        ret = 0;
        break;
    }
    case SYS_CHDIR:
        if (get_path(path, r->ebx) >= 0) {
            int i = fs_lookup(path); struct stat st;
            if (i >= 0 && !fs_stat(i, &st) && st.type == T_DIR && !fs_normalize(path, task_current()->cwd)) ret = 0;
        }
        break;
    case SYS_GETCWD: {    /* (buf, size) */
        u32 l = strlen(task_current()->cwd) + 1;
        if (r->ecx >= l && user_range_ok(r->ebx, l)) { memcpy((void *)r->ebx, task_current()->cwd, l); ret = 0; }
        break;
    }
    case SYS_CONNECT: {   /* (ip in host order, port) -> fd */
        int s = tcp_connect(r->ebx, (u16)r->ecx);
        if (s < 0) break;
        struct file *f = file_socket(s);
        ret = f ? fd_install(f) : -1;
        if (ret < 0) { if (f) { f->type = F_NONE; file_close(f); } tcp_close(s); }
        break;
    }
    case SYS_PING: ret = net_ping(r->ebx, 200); break;     /* (ip) -> round trip in ms, or -1 */
    case SYS_POWEROFF:
        printk("\n[kernel] power off\n");
        outw(0x604, 0x2000);      /* QEMU (PIIX4 ACPI) */
        outw(0xB004, 0x2000);     /* older QEMU / Bochs */
        for (;;) __asm__ volatile ("cli; hlt");
    default: break;
    }
    r->eax = (u32)ret;
}
