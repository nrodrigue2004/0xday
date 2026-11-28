#pragma once
#include "types.h"
#define SECTOR 512
int  ata_init(void);                                   /* detect the primary master; returns sector count or 0 */
int  ata_read(u32 lba, u32 count, void *buf);          /* 0 on success */
int  ata_write(u32 lba, u32 count, const void *buf);
