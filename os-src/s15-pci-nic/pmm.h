#pragma once
#include "types.h"
#include "multiboot.h"
#define FRAME_SIZE 4096
void pmm_init(struct multiboot_info *mbi);
u32  pmm_alloc_frame(void);          /* physical address of a free 4 KiB frame, or 0 if out of memory */
void pmm_free_frame(u32 phys);
u32  pmm_free_frames(void);
u32  pmm_total_frames(void);         /* frames of RAM below 4 GiB that the map reports as usable */
u32  pmm_max_phys(void);             /* highest usable physical address + 1 (clamped to 4 GiB) */
u32  pmm_alloc_contig(u32 n);          /* n physically adjacent frames (for DMA buffers); 0 if none */
