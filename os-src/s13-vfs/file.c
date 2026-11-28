#include "file.h"
#include "heap.h"
#include "printk.h"
#include "string.h"

static struct file console = { F_CONSOLE, 1 << 20, 1, 1, 0, 0, 0 };

struct file *file_console(void) { return &console; }

struct file *file_dup(struct file *f) { f->refs++; return f; }

void file_close(struct file *f)
{
    if (!f || f->type == F_CONSOLE) return;
    if (--f->refs == 0) kfree(f);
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
    if (f->type == F_CONSOLE) return 0;                         /* stage 14 adds keyboard input */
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
    if (f->append) { struct stat st; fs_stat(f->ino, &st); f->off = st.size; }
    int r = fs_write(f->ino, f->off, buf, n);
    if (r > 0) f->off += (u32)r;
    return r;
}
