#include "fs.h"
#include "ata.h"
#include "string.h"
#include "printk.h"
#include "cpu.h"

/* Every public function runs with interrupts off (see LOCK). That makes the filesystem atomic with
 * respect to other tasks, which is the simplest correct locking for a single-CPU kernel.
 * Writes go straight to disk (write-through): slow, but a crash never loses acknowledged data. */
#define LOCK()   u32 _f = irq_save()
#define UNLOCK() irq_restore(_f)

static struct superblock sb;

static int bread(u32 blk, void *buf)        { return ata_read(blk * 2, 2, buf); }
static int bwrite(u32 blk, const void *buf) { return ata_write(blk * 2, 2, buf); }

/* ---- bitmaps ---- */
static int bit_alloc(u32 bmap_blk, u32 first, u32 limit)
{
    u8 b[BLOCK];
    bread(bmap_blk, b);
    for (u32 i = first; i < limit; i++) {
        if (!(b[i >> 3] & (1 << (i & 7)))) { b[i >> 3] |= (u8)(1 << (i & 7)); bwrite(bmap_blk, b); return (int)i; }
    }
    return -1;
}
static void bit_free(u32 bmap_blk, u32 i)
{
    u8 b[BLOCK];
    bread(bmap_blk, b);
    b[i >> 3] &= (u8)~(1 << (i & 7));
    bwrite(bmap_blk, b);
}

/* ---- inodes ---- */
static void iget(int ino, struct dinode *d)
{
    u8 b[BLOCK];
    bread(sb.itable + (u32)ino / (BLOCK / sizeof(struct dinode)), b);
    memcpy(d, b + ((u32)ino % (BLOCK / sizeof(struct dinode))) * sizeof(struct dinode), sizeof *d);
}
static void iput(int ino, const struct dinode *d)
{
    u8 b[BLOCK];
    u32 blk = sb.itable + (u32)ino / (BLOCK / sizeof(struct dinode));
    bread(blk, b);
    memcpy(b + ((u32)ino % (BLOCK / sizeof(struct dinode))) * sizeof(struct dinode), d, sizeof *d);
    bwrite(blk, b);
}
static int ialloc(int type)
{
    int ino = bit_alloc(sb.ibitmap, 1, NINODE);
    if (ino < 0) return -1;
    struct dinode d;
    memset(&d, 0, sizeof d);
    d.type = (u16)type; d.nlink = 1;
    iput(ino, &d);
    return ino;
}

/* Map file block number -> disk block. With alloc, allocate missing blocks (zeroed). 0 = none/out of space. */
static u32 bmap(struct dinode *d, u32 fb, int alloc)
{
    u8 z[BLOCK];
    if (fb < NDIRECT) {
        if (!d->direct[fb] && alloc) {
            int n = bit_alloc(sb.bbitmap, sb.data, sb.nblocks);
            if (n < 0) return 0;
            memset(z, 0, BLOCK); bwrite((u32)n, z);
            d->direct[fb] = (u32)n;
        }
        return d->direct[fb];
    }
    fb -= NDIRECT;
    if (fb >= BLOCK / 4) return 0;                                   /* file too large */
    if (!d->indirect) {
        if (!alloc) return 0;
        int n = bit_alloc(sb.bbitmap, sb.data, sb.nblocks);
        if (n < 0) return 0;
        memset(z, 0, BLOCK); bwrite((u32)n, z);
        d->indirect = (u32)n;
    }
    u32 tbl[BLOCK / 4];
    bread(d->indirect, tbl);
    if (!tbl[fb] && alloc) {
        int n = bit_alloc(sb.bbitmap, sb.data, sb.nblocks);
        if (n < 0) return 0;
        memset(z, 0, BLOCK); bwrite((u32)n, z);
        tbl[fb] = (u32)n;
        bwrite(d->indirect, tbl);
    }
    return tbl[fb];
}

static int read_i(int ino, u32 off, void *buf, u32 n)
{
    struct dinode d; iget(ino, &d);
    if (off >= d.size) return 0;
    if (n > d.size - off) n = d.size - off;
    u8 blk[BLOCK]; u32 done = 0;
    while (done < n) {
        u32 b = bmap(&d, (off + done) / BLOCK, 0);
        u32 o = (off + done) % BLOCK, c = BLOCK - o;
        if (c > n - done) c = n - done;
        if (b) bread(b, blk); else memset(blk, 0, BLOCK);            /* hole reads as zeros */
        memcpy((u8 *)buf + done, blk + o, c);
        done += c;
    }
    return (int)done;
}

static int write_i(int ino, u32 off, const void *buf, u32 n)
{
    struct dinode d; iget(ino, &d);
    u8 blk[BLOCK]; u32 done = 0;
    while (done < n) {
        u32 b = bmap(&d, (off + done) / BLOCK, 1);
        if (!b) break;                                               /* disk full or file too big */
        u32 o = (off + done) % BLOCK, c = BLOCK - o;
        if (c > n - done) c = n - done;
        if (c < BLOCK) bread(b, blk);                                /* read-modify-write partial blocks */
        memcpy(blk + o, (const u8 *)buf + done, c);
        bwrite(b, blk);
        done += c;
    }
    if (off + done > d.size) d.size = off + done;
    iput(ino, &d);
    return (int)done;
}

static void free_blocks(struct dinode *d)
{
    for (int i = 0; i < NDIRECT; i++) if (d->direct[i]) { bit_free(sb.bbitmap, d->direct[i]); d->direct[i] = 0; }
    if (d->indirect) {
        u32 tbl[BLOCK / 4]; bread(d->indirect, tbl);
        for (u32 i = 0; i < BLOCK / 4; i++) if (tbl[i]) bit_free(sb.bbitmap, tbl[i]);
        bit_free(sb.bbitmap, d->indirect); d->indirect = 0;
    }
    d->size = 0;
}

/* ---- directories and paths ---- */
static int dir_find(int dino, const char *name, u32 *slot_off)
{
    struct dinode d; iget(dino, &d);
    if (d.type != T_DIR) return -1;
    struct dirent e;
    for (u32 off = 0; off < d.size; off += sizeof e) {
        read_i(dino, off, &e, sizeof e);
        if (e.ino && !strcmp(e.name, name)) { if (slot_off) *slot_off = off; return (int)e.ino; }
    }
    return -1;
}

static int dir_add(int dino, const char *name, int ino)
{
    struct dinode d; iget(dino, &d);
    struct dirent e; u32 off;
    for (off = 0; off < d.size; off += sizeof e) {                   /* reuse a deleted slot */
        read_i(dino, off, &e, sizeof e);
        if (!e.ino) break;
    }
    memset(&e, 0, sizeof e);
    e.ino = (u32)ino;
    strncpy(e.name, name, NAME_MAX);
    return write_i(dino, off, &e, sizeof e) == sizeof e ? 0 : -1;
}

/* Split "/a/b/../c" into components, resolving . and .. textually (there are no dot entries on disk).
 * Returns the number of components in comps[]; each is a pointer into the scratch copy. */
static int split_path(const char *path, char *scratch, char **comps, int max)
{
    int n = 0; u32 len = 0;
    while (path[len] && len < 255) { scratch[len] = path[len]; len++; }
    scratch[len] = 0;
    char *p = scratch;
    while (*p) {
        while (*p == '/') p++;
        if (!*p) break;
        char *s = p;
        while (*p && *p != '/') p++;
        if (*p) *p++ = 0;
        if (!strcmp(s, ".")) continue;
        if (!strcmp(s, "..")) { if (n) n--; continue; }
        if (n >= max) return -1;
        comps[n++] = s;
    }
    return n;
}

/* Resolve all but the last component: returns the parent directory inode and sets *last. */
static int walk(const char *path, int stop_before_last, const char **last_out, char *scratch, char **comps)
{
    if (path[0] != '/') return -1;                                   /* absolute paths only */
    int n = split_path(path, scratch, comps, 16);
    if (n < 0) return -1;
    int cur = 1, end = stop_before_last ? n - 1 : n;
    for (int i = 0; i < end; i++) {
        if (strlen(comps[i]) > NAME_MAX) return -1;
        cur = dir_find(cur, comps[i], 0);
        if (cur < 0) return -1;
    }
    if (stop_before_last) { if (n == 0) return -1; *last_out = comps[n - 1]; }
    return cur;
}

int fs_mount(void)
{
    u8 b[BLOCK];
    if (bread(0, b)) return -1;
    memcpy(&sb, b, sizeof sb);
    return sb.magic == FS_MAGIC ? 0 : -1;
}

int fs_lookup(const char *path)
{
    LOCK();
    char scratch[256], *comps[16];
    int r = walk(path, 0, 0, scratch, comps);
    UNLOCK();
    return r;
}

int fs_create(const char *path, int type)
{
    LOCK();
    char scratch[256], *comps[16]; const char *last;
    int r = -1;
    int parent = walk(path, 1, &last, scratch, comps);
    if (parent >= 0 && strlen(last) <= NAME_MAX && dir_find(parent, last, 0) < 0) {
        int ino = ialloc(type);
        if (ino >= 0) { if (dir_add(parent, last, ino) == 0) r = ino; else { bit_free(sb.ibitmap, (u32)ino); } }
    }
    UNLOCK();
    return r;
}

int fs_read(int ino, u32 off, void *buf, u32 n)       { LOCK(); int r = read_i(ino, off, buf, n); UNLOCK(); return r; }
int fs_write(int ino, u32 off, const void *buf, u32 n){ LOCK(); int r = write_i(ino, off, buf, n); UNLOCK(); return r; }

int fs_truncate(int ino)
{
    LOCK();
    struct dinode d; iget(ino, &d);
    free_blocks(&d);
    iput(ino, &d);
    UNLOCK();
    return 0;
}

int fs_stat(int ino, struct stat *st)
{
    LOCK();
    struct dinode d; iget(ino, &d);
    st->type = d.type; st->size = d.size; st->ino = (u32)ino;
    UNLOCK();
    return d.type == T_FREE ? -1 : 0;
}

int fs_unlink(const char *path)
{
    LOCK();
    char scratch[256], *comps[16]; const char *last;
    int r = -1;
    int parent = walk(path, 1, &last, scratch, comps);
    u32 slot;
    int ino = parent >= 0 ? dir_find(parent, last, &slot) : -1;
    if (ino > 1) {
        struct dinode d; iget(ino, &d);
        int empty = 1;
        if (d.type == T_DIR) {
            struct dirent e;
            for (u32 off = 0; off < d.size; off += sizeof e) { read_i(ino, off, &e, sizeof e); if (e.ino) empty = 0; }
        }
        if (empty) {
            struct dirent z; memset(&z, 0, sizeof z);
            write_i(parent, slot, &z, sizeof z);               /* clear the directory entry */
            free_blocks(&d);
            d.type = T_FREE; iput(ino, &d);
            bit_free(sb.ibitmap, (u32)ino);
            r = 0;
        }
    }
    UNLOCK();
    return r;
}

int fs_readdir(int dino, u32 index, char *name, int *type)
{
    LOCK();
    struct dinode d; iget(dino, &d);
    int r = -1; u32 seen = 0;
    struct dirent e;
    if (d.type == T_DIR) {
        for (u32 off = 0; off < d.size; off += sizeof e) {
            read_i(dino, off, &e, sizeof e);
            if (!e.ino) continue;
            if (seen++ == index) {
                struct dinode c; iget((int)e.ino, &c);
                strncpy(name, e.name, NAME_MAX); name[NAME_MAX] = 0;
                *type = c.type; r = 0; break;
            }
        }
    }
    UNLOCK();
    return r;
}

int fs_normalize(const char *path, char *out)
{
    char scratch[256], *comps[16];
    if (path[0] != '/') return -1;
    int n = split_path(path, scratch, comps, 16);
    if (n < 0) return -1;
    u32 o = 0;
    out[o++] = '/';
    for (int i = 0; i < n; i++) {
        u32 l = strlen(comps[i]);
        if (o + l + 2 > 128) return -1;
        for (u32 k = 0; k < l; k++) out[o++] = comps[i][k];
        if (i + 1 < n) out[o++] = '/';
    }
    out[o] = 0;
    return 0;
}
