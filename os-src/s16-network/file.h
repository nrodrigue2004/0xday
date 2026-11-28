#pragma once
#include "types.h"
#include "fs.h"

#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR   2
#define O_CREAT  0x40
#define O_TRUNC  0x200
#define O_APPEND 0x400
#define NFD 16

enum { F_NONE, F_CONSOLE, F_INODE, F_PIPE, F_SOCK };
struct pipe;

/* One open file description. Shared between descriptors that were dup'ed or inherited, which is
 * why the offset lives here and not in the fd table, and why it is reference counted. */
struct file {
    int type;
    int refs;
    int readable, writable;
    int ino;
    u32 off;
    int append;
    struct pipe *pipe;
    int sock;
};

struct file *file_console(void);                         /* the console, shared, for fds 0-2 */
struct file *file_open(const char *path, int flags);     /* NULL on error */
struct file *file_dup(struct file *f);                   /* refs++ */
void         file_close(struct file *f);                 /* refs--, free at 0 */
int          file_read(struct file *f, void *buf, u32 n);
int          file_write(struct file *f, const void *buf, u32 n);
int          file_pipe(struct file **rd, struct file **wr);   /* a connected pair; 0 ok */
struct file *file_socket(int sock);                   /* wrap a TCP socket in a file */
