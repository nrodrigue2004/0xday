#include "net.h"
#include "nic.h"
#include "timer.h"
#include "task.h"
#include "printk.h"
#include "string.h"
#include "cpu.h"

/* QEMU user-mode networking ("slirp") hands the guest 10.0.2.15, with the gateway at 10.0.2.2. */
u32 net_our_ip = IP4(10, 0, 2, 15);
static const u32 gw_ip = IP4(10, 0, 2, 2);
static const u32 netmask = IP4(255, 255, 255, 0);
static u8 our_mac[6];
static task_t *rx_task;

int net_in_rx_thread(void) { return task_current() == rx_task; }

/* The Internet checksum: 16-bit ones-complement sum of the data. Odd length is padded with a zero byte. */
u16 net_checksum(const void *data, u32 len, u32 sum)
{
    const u8 *p = data;
    for (; len > 1; len -= 2, p += 2) sum += (u32)(p[0] << 8 | p[1]);
    if (len) sum += (u32)(p[0] << 8);
    while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);
    return htons((u16)~sum);
}

/* ---------- Ethernet and ARP ---------- */
static struct { u32 ip; u8 mac[6]; int valid; } arp_cache[8];
static int arp_next;

static void arp_learn(u32 ip, const u8 *mac)
{
    for (int i = 0; i < 8; i++) if (arp_cache[i].valid && arp_cache[i].ip == ip) { memcpy(arp_cache[i].mac, mac, 6); return; }
    arp_cache[arp_next].ip = ip; arp_cache[arp_next].valid = 1; memcpy(arp_cache[arp_next].mac, mac, 6);
    arp_next = (arp_next + 1) & 7;
}

static int arp_lookup(u32 ip, u8 *mac)
{
    for (int i = 0; i < 8; i++) if (arp_cache[i].valid && arp_cache[i].ip == ip) { memcpy(mac, arp_cache[i].mac, 6); return 1; }
    return 0;
}

static int eth_send(const u8 *dst, u16 type, const void *payload, u32 len)
{
    u8 frame[1514];
    if (len > sizeof frame - sizeof(struct eth_hdr)) return -1;
    struct eth_hdr *e = (struct eth_hdr *)frame;
    memcpy(e->dst, dst, 6); memcpy(e->src, our_mac, 6); e->type = htons(type);
    memcpy(frame + sizeof *e, payload, len);
    return nic_send(frame, sizeof *e + len);
}

static void arp_send(u16 op, const u8 *tha, u32 tpa)
{
    static const u8 bcast[6] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };
    struct arp_pkt a;
    a.htype = htons(1); a.ptype = htons(ETH_IP); a.hlen = 6; a.plen = 4; a.op = htons(op);
    memcpy(a.sha, our_mac, 6); a.spa = htonl(net_our_ip);
    if (op == 1) memset(a.tha, 0, 6); else memcpy(a.tha, tha, 6);
    a.tpa = htonl(tpa);
    eth_send(op == 1 ? bcast : tha, ETH_ARP, &a, sizeof a);
}

int arp_resolve(u32 ip, u8 mac[6])
{
    u32 next = ((ip ^ net_our_ip) & netmask) ? gw_ip : ip;          /* off-link traffic goes via the gateway */
    if (arp_lookup(next, mac)) return 0;
    if (net_in_rx_thread()) return -1;                              /* the thread that processes replies must never wait for one */
    for (int tries = 0; tries < 3; tries++) {
        arp_send(1, 0, next);
        for (int t = 0; t < 70; t++) { if (arp_lookup(next, mac)) return 0; task_sleep(1); }
    }
    return -1;
}

static void arp_input(const u8 *pkt, u32 len)
{
    if (len < sizeof(struct arp_pkt)) return;
    const struct arp_pkt *a = (const struct arp_pkt *)pkt;
    if (ntohs(a->htype) != 1 || ntohs(a->ptype) != ETH_IP) return;
    arp_learn(ntohl(a->spa), a->sha);
    if (ntohs(a->op) == 1 && ntohl(a->tpa) == net_our_ip) arp_send(2, a->sha, ntohl(a->spa));
}

/* ---------- IPv4 ---------- */
int ip_send_mac(u32 dst, const u8 *dstmac, u8 proto, const void *payload, u32 len)
{
    static u16 id;
    u8 pkt[1500];
    if (len > sizeof pkt - sizeof(struct ip_hdr)) return -1;
    struct ip_hdr *h = (struct ip_hdr *)pkt;
    h->ver_ihl = 0x45; h->tos = 0;
    h->len = htons((u16)(sizeof *h + len));
    h->id = htons(id++); h->frag = 0; h->ttl = 64; h->proto = proto; h->csum = 0;
    h->src = htonl(net_our_ip); h->dst = htonl(dst);
    h->csum = net_checksum(h, sizeof *h, 0);
    memcpy(pkt + sizeof *h, payload, len);
    return eth_send(dstmac, ETH_IP, pkt, sizeof *h + len);
}

int ip_send(u32 dst, u8 proto, const void *payload, u32 len)
{
    u8 mac[6];
    if (arp_resolve(dst, mac)) return -1;
    return ip_send_mac(dst, mac, proto, payload, len);
}

/* ---------- ICMP ---------- */
static volatile u16 ping_seq, ping_got;
static volatile u32 ping_sent_at, ping_rtt;

static void icmp_input(const struct ip_hdr *ip, const u8 *src_mac, const u8 *pkt, u32 len)
{
    if (len < sizeof(struct icmp_hdr)) return;
    const struct icmp_hdr *h = (const struct icmp_hdr *)pkt;
    if (net_checksum(pkt, len, 0) != 0) return;                      /* a correct packet sums to zero */
    if (h->type == 8) {                                              /* echo request: answer it */
        u8 reply[1480];
        if (len > sizeof reply) return;
        memcpy(reply, pkt, len);
        ((struct icmp_hdr *)reply)->type = 0;
        ((struct icmp_hdr *)reply)->csum = 0;
        ((struct icmp_hdr *)reply)->csum = net_checksum(reply, len, 0);
        ip_send_mac(ntohl(ip->src), src_mac, IPPROTO_ICMP, reply, len);
    } else if (h->type == 0 && ntohs(h->id) == 0xD00D && ntohs(h->seq) == ping_seq) {
        ping_rtt = (timer_ticks() - ping_sent_at) * (1000 / TIMER_HZ);
        ping_got = 1;
    }
}

int net_ping(u32 ip, u32 timeout)
{
    u8 pkt[8 + 32];
    struct icmp_hdr *h = (struct icmp_hdr *)pkt;
    h->type = 8; h->code = 0; h->csum = 0; h->id = htons(0xD00D); h->seq = htons(++ping_seq);
    for (int i = 0; i < 32; i++) pkt[8 + i] = (u8)('a' + i % 26);
    h->csum = net_checksum(pkt, sizeof pkt, 0);
    ping_got = 0;
    ping_sent_at = timer_ticks();
    if (ip_send(ip, IPPROTO_ICMP, pkt, sizeof pkt)) return -1;
    for (u32 t = 0; t < timeout && !ping_got; t++) task_sleep(1);
    return ping_got ? (int)ping_rtt : -1;
}

/* ---------- UDP ---------- */
/* The pseudo header (addresses, protocol, length) is summed as 16-bit words of the HOST-order addresses:
 * 10.0.2.15 = 0x0A00020F contributes 0x0A00 + 0x020F. Getting byte order wrong here gives a checksum
 * that real stacks silently drop. */
#define MAXUDP 4
static struct { u16 port; udp_handler fn; } udp_ports[MAXUDP];

void udp_bind(u16 port, udp_handler fn)
{
    for (int i = 0; i < MAXUDP; i++) if (!udp_ports[i].fn) { udp_ports[i].port = port; udp_ports[i].fn = fn; return; }
}

static u16 l4_checksum(u32 src, u32 dst, u8 proto, const void *seg, u32 len)
{
    u32 sum = (src >> 16) + (src & 0xFFFF) + (dst >> 16) + (dst & 0xFFFF) + proto + len;   /* pseudo header */
    return net_checksum(seg, len, sum);
}

static int udp_out(u32 dst, const u8 *mac, u16 dport, u16 sport, const void *data, u32 len)
{
    u8 pkt[1480];
    if (len > sizeof pkt - sizeof(struct udp_hdr)) return -1;
    struct udp_hdr *h = (struct udp_hdr *)pkt;
    h->sport = htons(sport); h->dport = htons(dport); h->len = htons((u16)(sizeof *h + len)); h->csum = 0;
    memcpy(pkt + sizeof *h, data, len);
    h->csum = l4_checksum(net_our_ip, dst, IPPROTO_UDP, pkt, sizeof *h + len);
    return mac ? ip_send_mac(dst, mac, IPPROTO_UDP, pkt, sizeof *h + len) : ip_send(dst, IPPROTO_UDP, pkt, sizeof *h + len);
}
int udp_send(u32 dst, u16 dport, u16 sport, const void *d, u32 n) { return udp_out(dst, 0, dport, sport, d, n); }
int udp_reply(u32 dst, const u8 *mac, u16 dport, u16 sport, const void *d, u32 n) { return udp_out(dst, mac, dport, sport, d, n); }

static void udp_input(const struct ip_hdr *ip, const u8 *src_mac, const u8 *pkt, u32 len)
{
    if (len < sizeof(struct udp_hdr)) return;
    const struct udp_hdr *h = (const struct udp_hdr *)pkt;
    u32 ulen = ntohs(h->len);
    if (ulen < sizeof *h || ulen > len) return;
    for (int i = 0; i < MAXUDP; i++)
        if (udp_ports[i].fn && udp_ports[i].port == ntohs(h->dport))
            udp_ports[i].fn(ntohl(ip->src), src_mac, ntohs(h->sport), pkt + sizeof *h, ulen - sizeof *h);
}

static void echo_server(u32 src, const u8 *mac, u16 sport, const u8 *data, u32 len)
{
    printk("[udp echo] %u bytes from %u.%u.%u.%u:%u\n", len, src >> 24, (src >> 16) & 255, (src >> 8) & 255, src & 255, sport);
    udp_reply(src, mac, sport, 7777, data, len);
}

/* ---------- the receive path ---------- */
static void ip_input(const u8 *frame, u32 len)
{
    const struct eth_hdr *e = (const struct eth_hdr *)frame;
    const u8 *p = frame + sizeof *e;
    u32 plen = len - sizeof *e;
    if (plen < sizeof(struct ip_hdr)) return;
    const struct ip_hdr *ip = (const struct ip_hdr *)p;
    u32 ihl = (ip->ver_ihl & 15) * 4, tot = ntohs(ip->len);
    if ((ip->ver_ihl >> 4) != 4 || ihl < 20 || tot < ihl || tot > plen) return;       /* malformed: never trust the length field */
    if (net_checksum(p, ihl, 0) != 0) return;
    u32 dst = ntohl(ip->dst);
    if (dst != net_our_ip && dst != 0xFFFFFFFF) return;
    if (ntohs(ip->frag) & 0x3FFF) return;                                              /* fragments: not supported */
    switch (ip->proto) {
    case IPPROTO_ICMP: icmp_input(ip, e->src, p + ihl, tot - ihl); break;
    case IPPROTO_UDP:  udp_input(ip, e->src, p + ihl, tot - ihl); break;
    case IPPROTO_TCP:  tcp_input(ip, p + ihl, tot - ihl); break;
    }
}

static void frame_input(const u8 *frame, u32 len)
{
    if (len < sizeof(struct eth_hdr)) return;
    u16 type = ntohs(((const struct eth_hdr *)frame)->type);
    if (type == ETH_ARP) arp_input(frame + sizeof(struct eth_hdr), len - sizeof(struct eth_hdr));
    else if (type == ETH_IP) ip_input(frame, len);
}

static void rx_thread(void *arg)
{
    (void)arg;
    static u8 buf[1600];
    for (;;) {
        int n = nic_recv(buf, sizeof buf);
        if (n == 0) { task_sleep(1); continue; }
        if (n < 0) continue;
        u32 f = irq_save();                    /* one frame at a time, atomic with respect to syscalls */
        frame_input(buf, (u32)n);
        irq_restore(f);
    }
}

void net_init(void)
{
    nic_mac(our_mac);
    udp_bind(7777, echo_server);
    rx_task = task_create("net-rx", rx_thread, 0);
}
