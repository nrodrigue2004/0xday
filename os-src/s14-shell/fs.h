#pragma once
#include "types.h"

/* 0xFS: a small Unix-style filesystem. 1 KiB blocks. Layout:
 *   block 0           superblock
 *   block 1           inode bitmap
 *   block 2           block bitmap (one bit per block: 8192 blocks = 8 MiB max)
 *   blocks 3..18      inode table (256 inodes x 64 bytes)
 *   blocks 19..       data
 * An inode has 12 direct blocks and one indirect block, so a file is at most 268 KiB.
 * A directory is a file made of 32-byte entries: u32 inode, char name[28]. Inode 1 is the root. */
#define FS_MAGIC     0x3058465Au      /* "ZFX0" little endian: whatever, just be unique */
#define BLOCK        1024
#define NDIRECT      12
#define NINODE       256
#define NAME_MAX     27
#define T_FREE 0
#define T_FILE 1
#define T_DIR  2

struct superblock {
    u32 magic, nblocks, ninodes;
    u32 ibitmap, bbitmap, itable, data;
};
struct dinode {
    u16 type, nlink;
    u32 size;
    u32 direct[NDIRECT];
    u32 indirect;
    u32 pad;
};
struct dirent { u32 ino; char name[28]; };
struct stat { u32 type, size, ino; };

int fs_mount(void);                                          /* 0 ok */
int fs_lookup(const char *path);                             /* inode number or -1; handles ., .. and // */
int fs_create(const char *path, int type);                   /* new empty file or directory; inode or -1 */
int fs_read(int ino, u32 off, void *buf, u32 n);             /* bytes read */
int fs_write(int ino, u32 off, const void *buf, u32 n);      /* bytes written (grows the file) */
int fs_truncate(int ino);
int fs_stat(int ino, struct stat *st);
int fs_unlink(const char *path);                             /* file, or empty directory */
int fs_readdir(int dirino, u32 index, char *name, int *type);/* 0 and fills name/type, or -1 at the end */
int fs_normalize(const char *path, char *out);         /* canonical absolute form, no . or ..; 0 ok */
