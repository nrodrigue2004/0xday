#pragma once
#include "types.h"
struct elf32_ehdr {
    u8  ident[16];
    u16 type, machine;
    u32 version, entry, phoff, shoff, flags;
    u16 ehsize, phentsize, phnum, shentsize, shnum, shstrndx;
} __attribute__((packed));
struct elf32_phdr {
    u32 type, offset, vaddr, paddr, filesz, memsz, flags, align;
} __attribute__((packed));
#define PT_LOAD 1
#define PF_X 1
#define PF_W 2
#define PF_R 4
#include "vmm.h"
/* Map the PT_LOAD segments of an ELF image into `dir`. Returns the entry point or 0 on any problem. */
u32 elf_load(pde_t *dir, const u8 *img, u32 len);
