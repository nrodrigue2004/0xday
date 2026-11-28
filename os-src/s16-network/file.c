#include "file.h"
#include "heap.h"
#include "printk.h"
#include "string.h"
#include "console.h"
#include "net.h"
#include "task.h"

static struct file console = { F_CONSOLE, 1 << 20, 1, 1, 0, 0, 0, 0, 0 };

/* A pipe is a bounded kernel buffer with a read end and a write end (two struct files).
 * readers/writers count open file descriptions on each end: when no writer is left, a reader
 * that has drained the buffer sees EOF; when no reader is left, writes fail. */
#define PIPE_BUF 1024
struct pipe { u8 buf[PIPE_BUF]; u32 head, tail, count; int readers, writers; };

struct file *file_console(void) { return &console; }

struct file *file_dup(struct file *f) { f->refs++; return f; }

void file_close(struct file *f)
{
    if (!f || f->type == F_CONSOLE) return;
    if (--f->refs > 0) return;
    if (f->type == F_SOCK) tcp_close(f->sock);
    if (f->type == F_PIPE) {
        if (f->readable) f->pipe->readers--;
        if (f->writable) f->pipe->writers--;
        if (!f->pipe->readers && !f->pipe->writers) kfree(f->pipe);
    }
    kfree(f);
}

int file_pipe(struct file **rd, struct file **wr)
{
    struct pipe *p = kcalloc(1, sizeof *p);
    struct file *r = kcalloc(1, sizeof *r), *w = kcalloc(1, sizeof *w);
    if (!p || !r || !w) { kfree(p); kfree(r); kfree(w); return -1; }
    p->readers = p->writers = 1;
    r->type = w->type = F_PIPE; r->refs = w->refs = 1; r->pipe = w->pipe = p;
    r->readable = 1; w->writable = 1;
    *rd = r; *wr = w;
    return 0;
}

static int pipe_read(struct file *f, void *buf, u32 n)
{
    struct pipe *p = f->pipe;
    while (p->count == 0) {
        if (p->writers == 0) return 0;                    /* EOF */
        task_sleep(1);
    }
    u32 k = 0;
    while (k < n && p->count) { ((u8 *)buf)[k++] = p->buf[p->tail]; p->tail = (p->tail + 1) % PIPE_BUF; p->count--; }
    return (int)k;
}

static int pipe_write(struct file *f, const void *buf, u32 n)
{
    struct pipe *p = f->pipe;
    for (u32 k = 0; k < n; ) {
        if (p->readers == 0) return -1;                   /* nobody will ever read this */
        if (p->count == PIPE_BUF) { task_sleep(1); continue; }
        p->buf[p->head] = ((const u8 *)buf)[k++]; p->head = (p->head + 1) % PIPE_BUF; p->count++;
    }
    return (int)n;
}

struct file *file_open(const char *path, int flags)
{
    int ino = fs_lookup(path);
    if (ino < 0 && (flags & O_CREAT)) ino = fs_create(path, T_FILE);
    if (ino < 0) return 0;
    struct stat st;
    if (fs_stat(ino, &st) || st.type != T_FILE) return 0;      /* directories are read with readdir */
    if (flags & O_TRUNC) fs_truncate(ino);
    struct file *f = kcalloc(1, sizeof *f);
    if (!f) return 0;
    f->type = F_INODE; f->refs = 1; f->ino = ino;
    int mode = flags & 3;
    f->readable = mode == O_RDONLY || mode == O_RDWR;
    f->writable = mode == O_WRONLY || mode == O_RDWR;
    f->append = !!(flags & O_APPEND);
    return f;
}

int file_read(struct file *f, void *buf, u32 n)
{
    if (!f->readable) return -1;
    if (f->type == F_CONSOLE) return console_read(buf, n);
    if (f->type == F_PIPE) return pipe_read(f, buf, n);
    if (f->type == F_SOCK) return tcp_read(f->sock, buf, n);
    int r = fs_read(f->ino, f->off, buf, n);
    if (r > 0) f->off += (u32)r;
    return r;
}

int file_write(struct file *f, const void *buf, u32 n)
{
    if (!f->writable) return -1;
    if (f->type == F_CONSOLE) {
        for (u32 i = 0; i < n; i++) console_putc(((const char *)buf)[i]);
        return (int)n;
    }
    if (f->type == F_PIPE) return pipe_write(f, buf, n);
    if (f->type == F_SOCK) return tcp_write(f->sock, buf, n);
    if (f->append) { struct stat st; fs_stat(f->ino, &st); f->off = st.size; }
    int r = fs_write(f->ino, f->off, buf, n);
    if (r > 0) f->off += (u32)r;
    return r;
}

struct file *file_socket(int sock)
{
    struct file *f = kcalloc(1, sizeof *f);
    if (!f) return 0;
    f->type = F_SOCK; f->refs = 1; f->readable = f->writable = 1; f->sock = sock;
    return f;
}
