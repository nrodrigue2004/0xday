#pragma once
#include "types.h"
void gdt_init(void);
#define SEL_KCODE 0x08
#define SEL_KDATA 0x10
#define SEL_UCODE 0x18   /* used from stage 10 (add | 3 for RPL 3) */
#define SEL_UDATA 0x20
#define SEL_TSS   0x28
void tss_set_kstack(u32 esp0);   /* call on every task switch */
