#include "nic.h"
#include "pci.h"
#include "pmm.h"
#include "io.h"
#include "printk.h"
#include "string.h"
#include "cpu.h"

/* Realtek RTL8139 (the simplest NIC QEMU emulates). Registers are in I/O space at BAR0.
 * Receive: the card DMAs frames into one ring buffer. Transmit: four descriptors, each pointing at
 * a buffer. All buffers must be PHYSICALLY contiguous memory, which pmm_alloc_contig provides. */
#define REG_MAC    0x00
#define REG_TSD    0x10   /* + 4*i : transmit status/length */
#define REG_TSAD   0x20   /* + 4*i : transmit buffer address */
#define REG_RBSTART 0x30
#define REG_CMD    0x37
#define REG_CAPR   0x38
#define REG_IMR    0x3C
#define REG_ISR    0x3E
#define REG_RCR    0x44
#define REG_CONFIG1 0x52

#define RX_LEN 8192
#define RX_BUF (RX_LEN + 16 + 1500)

static u16 io;
static u8 mac[6];
static u8 *rxbuf, *txbuf[4];
static u32 rx_off;
static int tx_cur;

void nic_mac(u8 m[6]) { memcpy(m, mac, 6); }

int nic_init(void)
{
    struct pci_dev *d = pci_find(0x10EC, 0x8139);
    if (!d) return -1;
    io = (u16)(d->bar[0] & ~3u);
    pci_enable_busmaster(d);

    outb(io + REG_CONFIG1, 0x00);                         /* power on */
    outb(io + REG_CMD, 0x10);                             /* software reset */
    for (int i = 0; i < 100000 && (inb(io + REG_CMD) & 0x10); i++) { }

    rxbuf = (u8 *)pmm_alloc_contig((RX_BUF + 4095) / 4096);
    for (int i = 0; i < 4; i++) txbuf[i] = (u8 *)pmm_alloc_contig(1);
    if (!rxbuf || !txbuf[0] || !txbuf[1] || !txbuf[2] || !txbuf[3]) return -1;
    memset(rxbuf, 0, RX_BUF);

    outl(io + REG_RBSTART, (u32)rxbuf);                   /* identity map: physical == pointer */
    outw(io + REG_IMR, 0x0000);                           /* we poll; no interrupts */
    outl(io + REG_RCR, 0x0000008F);                       /* accept broadcast, multicast, unicast, promiscuous; WRAP */
    outb(io + REG_CMD, 0x0C);                             /* receiver and transmitter on */

    for (int i = 0; i < 6; i++) mac[i] = inb(io + REG_MAC + i);
    rx_off = 0;
    return 0;
}

int nic_send(const void *frame, u32 len)
{
    if (len > 1514) return -1;
    u32 f = irq_save();
    int i = tx_cur;
    tx_cur = (tx_cur + 1) & 3;
    memcpy(txbuf[i], frame, len);
    u32 n = len < 60 ? 60 : len;                          /* Ethernet minimum frame, without CRC */
    if (len < 60) memset(txbuf[i] + len, 0, 60 - len);
    outl(io + REG_TSAD + 4 * i, (u32)txbuf[i]);
    outl(io + REG_TSD + 4 * i, n);                        /* writing the length starts the transmit */
    for (int t = 0; t < 1000000; t++) {
        u32 s = inl(io + REG_TSD + 4 * i);
        if (s & 0x8000) { irq_restore(f); return 0; }     /* TOK */
        if (s & 0x4000) break;                            /* TUN underrun */
    }
    irq_restore(f);
    return -1;
}

int nic_recv(void *out, u32 max)
{
    if (inb(io + REG_CMD) & 0x01) return 0;               /* BUFE: ring empty */
    u32 f = irq_save();
    u16 status = *(u16 *)(rxbuf + rx_off);
    u16 len = *(u16 *)(rxbuf + rx_off + 2);               /* includes the 4-byte CRC */
    int r = 0;
    if ((status & 1) && len >= 4 && (u32)(len - 4) <= max) {
        r = len - 4;
        memcpy(out, rxbuf + rx_off + 4, (u32)r);
    }
    rx_off = (rx_off + len + 4 + 3) & ~3u;                /* header + data, dword aligned */
    if (rx_off >= RX_LEN) rx_off -= RX_LEN;
    outw(io + REG_CAPR, (u16)(rx_off - 16));              /* tell the card we consumed it (it keeps 16 bytes back) */
    irq_restore(f);
    return r ? r : -1;                                    /* -1: bad frame skipped */
}
