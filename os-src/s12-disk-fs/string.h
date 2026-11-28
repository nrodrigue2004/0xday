#pragma once
#include "types.h"
/* GCC may emit calls to these even in freestanding mode, so a kernel must provide them. */
void  *memcpy(void *d, const void *s, size_t n);
void  *memset(void *d, int c, size_t n);
void  *memmove(void *d, const void *s, size_t n);
int    memcmp(const void *a, const void *b, size_t n);
size_t strlen(const char *s);
int    strcmp(const char *a, const char *b);
char  *strncpy(char *d, const char *s, size_t n);
