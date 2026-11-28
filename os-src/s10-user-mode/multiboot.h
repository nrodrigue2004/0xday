#pragma once
#include "types.h"

#define MULTIBOOT_MAGIC 0x2BADB002
#define MB_INFO_MEM  (1u << 0)    /* mem_lower / mem_upper valid */
#define MB_INFO_MMAP (1u << 6)    /* mmap_length / mmap_addr valid */

struct multiboot_info {
    u32 flags;
    u32 mem_lower, mem_upper;     /* KiB below 1 MiB, KiB above 1 MiB */
    u32 boot_device, cmdline, mods_count, mods_addr;
    u32 syms[4];
    u32 mmap_length, mmap_addr;
} __attribute__((packed));

struct mmap_entry {
    u32 size;                     /* size of the rest of the entry; step = size + 4 */
    u64 addr, len;
    u32 type;                     /* 1 = usable RAM, anything else is reserved */
} __attribute__((packed));
