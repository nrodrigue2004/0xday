#include "heap.h"
#include "vmm.h"
#include "pmm.h"
#include "string.h"
#include "printk.h"

/* A first-fit free-list allocator with block splitting and coalescing, living in a region of
 * virtual memory that grows page by page (each new page is backed by a fresh frame).
 *
 * Layout: [hdr][payload][hdr][payload]... Blocks are contiguous, so "next" is just address math,
 * but we also keep a doubly linked list so coalescing with the previous block is O(1). */
#define HEAP_START 0xD0000000u
#define HEAP_MAX   0xE0000000u        /* 256 MiB of address space reserved */
#define MAGIC_USED 0xA110C8EDu
#define MAGIC_FREE 0xF4EE0000u
#define ALIGN      16u

struct block {
    u32 size;                  /* payload bytes, multiple of 16 */
    u32 magic;                 /* MAGIC_USED / MAGIC_FREE: catches double frees and overruns */
    struct block *next, *prev;
};
#define HDR sizeof(struct block)  /* 16 on i386: keeps payloads 16-byte aligned */

static struct block *head, *tail;
static u32 heap_end = HEAP_START;

/* Map more pages at the end and make them one free block (merged with a free tail). */
static int expand(u32 need)
{
    u32 bytes = (need + HDR + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
    if (heap_end + bytes > HEAP_MAX) return -1;
    for (u32 off = 0; off < bytes; off += PAGE_SIZE) {
        u32 f = pmm_alloc_frame();
        if (!f || vmm_map(heap_end + off, f, PTE_RW)) return -1;
    }
    struct block *b = (struct block *)heap_end;
    heap_end += bytes;
    b->size = bytes - HDR;
    b->magic = MAGIC_FREE;
    b->next = 0;
    b->prev = tail;
    if (tail) tail->next = b; else head = b;
    tail = b;
    if (b->prev && b->prev->magic == MAGIC_FREE) {      /* merge with a free tail */
        b->prev->size += HDR + b->size;
        b->prev->next = 0;
        tail = b->prev;
    }
    return 0;
}

void heap_init(void) { expand(PAGE_SIZE); }

void *kmalloc(size_t n)
{
    if (!n) return 0;
    n = (n + ALIGN - 1) & ~(ALIGN - 1);
    for (;;) {
        for (struct block *b = head; b; b = b->next) {
            if (b->magic == MAGIC_FREE && b->size >= n) {
                if (b->size >= n + HDR + ALIGN) {            /* split off the remainder */
                    struct block *r = (struct block *)((u8 *)b + HDR + n);
                    r->size = b->size - n - HDR;
                    r->magic = MAGIC_FREE;
                    r->next = b->next;
                    r->prev = b;
                    if (b->next) b->next->prev = r; else tail = r;
                    b->next = r;
                    b->size = n;
                }
                b->magic = MAGIC_USED;
                return (u8 *)b + HDR;
            }
        }
        if (expand(n)) return 0;                             /* out of memory */
    }
}

void kfree(void *p)
{
    if (!p) return;
    struct block *b = (struct block *)((u8 *)p - HDR);
    if (b->magic == MAGIC_FREE) panic("kfree: double free");
    if (b->magic != MAGIC_USED) panic("kfree: bad pointer or heap corruption");
    b->magic = MAGIC_FREE;
    if (b->next && b->next->magic == MAGIC_FREE) {           /* merge forward */
        b->size += HDR + b->next->size;
        b->next = b->next->next;
        if (b->next) b->next->prev = b; else tail = b;
    }
    if (b->prev && b->prev->magic == MAGIC_FREE) {           /* merge backward */
        b->prev->size += HDR + b->size;
        b->prev->next = b->next;
        if (b->next) b->next->prev = b->prev; else tail = b->prev;
    }
}

void *kcalloc(size_t n, size_t size)
{
    if (size && n > 0xFFFFFFFFu / size) return 0;            /* overflow check */
    void *p = kmalloc(n * size);
    if (p) memset(p, 0, n * size);
    return p;
}

void *krealloc(void *p, size_t n)
{
    if (!p) return kmalloc(n);
    struct block *b = (struct block *)((u8 *)p - HDR);
    if (b->size >= n) return p;
    void *q = kmalloc(n);
    if (q) { memcpy(q, p, b->size); kfree(p); }
    return q;
}

void heap_stats(u32 *used, u32 *fr, u32 *blocks)
{
    *used = *fr = *blocks = 0;
    for (struct block *b = head; b; b = b->next) {
        (*blocks)++;
        if (b->magic == MAGIC_USED) *used += b->size; else *fr += b->size;
    }
}

int heap_check(void)
{
    for (struct block *b = head; b; b = b->next) {
        if (b->magic != MAGIC_USED && b->magic != MAGIC_FREE) return 1;
        if (b->next && (u8 *)b + HDR + b->size != (u8 *)b->next) return 2;   /* gap or overlap */
        if (b->next && b->next->prev != b) return 3;
    }
    return 0;
}
