#pragma once
void gdt_init(void);
#define SEL_KCODE 0x08
#define SEL_KDATA 0x10
#define SEL_UCODE 0x18   /* used from stage 10 (add | 3 for RPL 3) */
#define SEL_UDATA 0x20
