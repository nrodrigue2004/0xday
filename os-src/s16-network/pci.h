#pragma once
#include "types.h"
struct pci_dev {
    u8 bus, dev, func;
    u16 vendor, device;
    u8 class, subclass;
    u32 bar[6];
    u8 irq;
};
void pci_scan(void);                                    /* enumerate and print every device */
struct pci_dev *pci_find(u16 vendor, u16 device);       /* NULL if absent */
u32  pci_read32(u8 bus, u8 dev, u8 func, u8 off);
void pci_write32(u8 bus, u8 dev, u8 func, u8 off, u32 val);
void pci_enable_busmaster(struct pci_dev *d);
