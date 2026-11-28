#pragma once
#include "types.h"
#define PAGE_SIZE 4096
#define PTE_P   0x001   /* present */
#define PTE_RW  0x002   /* writable */
#define PTE_US  0x004   /* user-accessible (stage 10) */

typedef u32 pde_t;
void  vmm_init(void);                                   /* build the kernel directory, turn paging on */
int   vmm_map(u32 virt, u32 phys, u32 flags);           /* 0 on success */
void  vmm_unmap(u32 virt);                              /* page is gone; its frame is NOT freed */
u32   vmm_virt_to_phys(u32 virt);                       /* 0 if unmapped */
pde_t *vmm_kernel_dir(void);
