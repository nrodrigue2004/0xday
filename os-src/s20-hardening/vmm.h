#pragma once
#include "types.h"
#define PAGE_SIZE 4096
#define PTE_P   0x001   /* present */
#define PTE_RW  0x002   /* writable */
#define PTE_US  0x004   /* user-accessible */

typedef u32 pde_t;
void   vmm_init(void);                                          /* build the kernel directory, turn paging on */
pde_t *vmm_kernel_dir(void);
pde_t *vmm_new_dir(void);                                       /* new address space: shares the kernel, empty user half */
void   vmm_free_dir(pde_t *dir);                                /* frees user pages, user page tables and the directory */
void   vmm_switch(pde_t *dir);                                  /* load cr3 */
int    vmm_map_in(pde_t *dir, u32 virt, u32 phys, u32 flags);   /* 0 on success */
void   vmm_unmap_in(pde_t *dir, u32 virt);
u32    vmm_phys_in(pde_t *dir, u32 virt);                       /* 0 if unmapped */
int    vmm_user_ok(pde_t *dir, u32 virt, u32 len);              /* every page present AND user-accessible? */
/* kernel-directory shorthands used by the heap */
int    vmm_map(u32 virt, u32 phys, u32 flags);
void   vmm_unmap(u32 virt);
u32    vmm_virt_to_phys(u32 virt);
void vmm_protect_ro(u32 from, u32 to);
