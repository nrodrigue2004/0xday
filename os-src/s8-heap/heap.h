#pragma once
#include "types.h"
void  heap_init(void);
void *kmalloc(size_t n);
void *kcalloc(size_t n, size_t size);
void *krealloc(void *p, size_t n);
void  kfree(void *p);
void  heap_stats(u32 *used_bytes, u32 *free_bytes, u32 *blocks);
int   heap_check(void);               /* walks the list, returns 0 if consistent */
