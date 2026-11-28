#include "pci.h"
#include "io.h"
#include "printk.h"

/* PCI configuration space, the "legacy" way: write an address to port 0xCF8, read or write the
 * data at 0xCFC. Address = enable bit | bus | device | function | register (dword aligned). */
#define MAXDEV 32
static struct pci_dev devs[MAXDEV];
static int ndev;

u32 pci_read32(u8 bus, u8 dev, u8 func, u8 off)
{
    outl(0xCF8, 0x80000000u | ((u32)bus << 16) | ((u32)dev << 11) | ((u32)func << 8) | (off & 0xFC));
    return inl(0xCFC);
}

void pci_write32(u8 bus, u8 dev, u8 func, u8 off, u32 val)
{
    outl(0xCF8, 0x80000000u | ((u32)bus << 16) | ((u32)dev << 11) | ((u32)func << 8) | (off & 0xFC));
    outl(0xCFC, val);
}

static const char *class_name(u8 c, u8 s)
{
    switch (c) {
    case 0x01: return s == 0x01 ? "IDE controller" : "storage";
    case 0x02: return "network";
    case 0x03: return "display";
    case 0x06: return s == 0x00 ? "host bridge" : s == 0x01 ? "ISA bridge" : "bridge";
    default:   return "other";
    }
}

void pci_scan(void)
{
    ndev = 0;
    for (int bus = 0; bus < 8; bus++)
        for (int dev = 0; dev < 32; dev++) {
            u32 id = pci_read32((u8)bus, (u8)dev, 0, 0);
            if ((id & 0xFFFF) == 0xFFFF) continue;                    /* no device */
            u8 hdr = (pci_read32((u8)bus, (u8)dev, 0, 0x0C) >> 16) & 0xFF;
            int nfunc = (hdr & 0x80) ? 8 : 1;                         /* multi-function device? */
            for (int fn = 0; fn < nfunc; fn++) {
                id = pci_read32((u8)bus, (u8)dev, (u8)fn, 0);
                if ((id & 0xFFFF) == 0xFFFF || ndev >= MAXDEV) continue;
                struct pci_dev *d = &devs[ndev++];
                d->bus = (u8)bus; d->dev = (u8)dev; d->func = (u8)fn;
                d->vendor = id & 0xFFFF; d->device = id >> 16;
                u32 cls = pci_read32(d->bus, d->dev, d->func, 0x08);
                d->class = cls >> 24; d->subclass = (cls >> 16) & 0xFF;
                for (int b = 0; b < 6; b++) d->bar[b] = pci_read32(d->bus, d->dev, d->func, (u8)(0x10 + 4 * b));
                d->irq = pci_read32(d->bus, d->dev, d->func, 0x3C) & 0xFF;
                printk("  %02x:%02x.%u  %04x:%04x  %s\n", d->bus, d->dev, d->func, d->vendor, d->device,
                       class_name(d->class, d->subclass));
            }
        }
}

struct pci_dev *pci_find(u16 vendor, u16 device)
{
    for (int i = 0; i < ndev; i++) if (devs[i].vendor == vendor && devs[i].device == device) return &devs[i];
    return 0;
}

/* Bit 2 of the command register lets the device act as a bus master: required before it may DMA. */
void pci_enable_busmaster(struct pci_dev *d)
{
    u32 cmd = pci_read32(d->bus, d->dev, d->func, 0x04);
    pci_write32(d->bus, d->dev, d->func, 0x04, cmd | 0x05);          /* I/O space + bus master */
}
