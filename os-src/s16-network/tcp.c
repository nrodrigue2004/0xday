#include "net.h"
#include "timer.h"
#include "task.h"
#include "printk.h"
#include "string.h"

/* A deliberately small TCP: client side only, one segment in flight (stop-and-wait), fixed receive
 * window, retransmission by timeout, no congestion control, no out-of-order buffering, no options.
 * It is enough to talk to a real server. See the chapter for what a real TCP adds. */
enum { TS_FREE, TS_SYN_SENT, TS_ESTABLISHED, TS_CLOSED };
#define NSOCK 4
#define RXSZ 8192
#define MSS 1000

struct tcb {
    int state;
    u16 lport, rport; u32 rip;
    u32 snd_nxt, snd_una, rcv_nxt;
    u8 rx[RXSZ]; u32 head, tail, count;
    int fin, reset;
};
static struct tcb socks[NSOCK];
static u16 next_port = 40000;

static int send_seg(struct tcb *t, u8 flags, const void *data, u32 len, u32 seq)
{
    u8 seg[sizeof(struct tcp_hdr) + MSS];
    struct tcp_hdr *h = (struct tcp_hdr *)seg;
    h->sport = htons(t->lport); h->dport = htons(t->rport);
    h->seq = htonl(seq); h->ack = htonl(flags & TCP_ACK ? t->rcv_nxt : 0);
    h->off_flags = htons((u16)((sizeof *h / 4) << 12 | flags));
    h->win = htons(RXSZ / 2); h->csum = 0; h->urg = 0;
    if (len) memcpy(seg + sizeof *h, data, len);
    u32 total = sizeof *h + len;
    /* checksum covers a pseudo header: addresses, protocol, length */
    u32 src = net_our_ip, dst = t->rip;           /* host order: see net.c */
    u32 sum = (src >> 16) + (src & 0xFFFF) + (dst >> 16) + (dst & 0xFFFF) + IPPROTO_TCP + total;
    h->csum = net_checksum(seg, total, sum);
    return ip_send(t->rip, IPPROTO_TCP, seg, total);
}

void tcp_input(const struct ip_hdr *ip, const u8 *seg, u32 len)
{
    if (len < sizeof(struct tcp_hdr)) return;
    const struct tcp_hdr *h = (const struct tcp_hdr *)seg;
    u32 src = ntohl(ip->src), dst = ntohl(ip->dst);
    u32 sum = (src >> 16) + (src & 0xFFFF) + (dst >> 16) + (dst & 0xFFFF) + IPPROTO_TCP + len;
    if (net_checksum(seg, len, sum) != 0) return;
    u32 hl = (ntohs(h->off_flags) >> 12) * 4, flags = ntohs(h->off_flags) & 0x3F;
    if (hl < sizeof *h || hl > len) return;
    u32 dlen = len - hl, seq = ntohl(h->seq), ack = ntohl(h->ack);

    struct tcb *t = 0;
    for (int i = 0; i < NSOCK; i++)
        if (socks[i].state != TS_FREE && socks[i].lport == ntohs(h->dport) && socks[i].rport == ntohs(h->sport) && socks[i].rip == ntohl(ip->src)) t = &socks[i];
    if (!t) return;

    if (flags & TCP_RST) { t->reset = 1; t->state = TS_CLOSED; return; }
    if (t->state == TS_SYN_SENT) {
        if ((flags & (TCP_SYN | TCP_ACK)) == (TCP_SYN | TCP_ACK) && ack == t->snd_nxt) {
            t->snd_una = ack; t->rcv_nxt = seq + 1;
            t->state = TS_ESTABLISHED;
            send_seg(t, TCP_ACK, 0, 0, t->snd_nxt);
        }
        return;
    }
    if (flags & TCP_ACK) {
        if ((i32)(ack - t->snd_una) > 0 && (i32)(ack - t->snd_nxt) <= 0) t->snd_una = ack;    /* only acknowledge what we sent */
    }
    if (dlen && seq == t->rcv_nxt && t->count + dlen <= RXSZ) {         /* in order and fits: accept */
        for (u32 i = 0; i < dlen; i++) { t->rx[t->head] = seg[hl + i]; t->head = (t->head + 1) % RXSZ; }
        t->count += dlen; t->rcv_nxt += dlen;
        send_seg(t, TCP_ACK, 0, 0, t->snd_nxt);
    } else if (dlen) {
        send_seg(t, TCP_ACK, 0, 0, t->snd_nxt);                         /* duplicate or out of order: say what we expect */
    }
    if ((flags & TCP_FIN) && seq + dlen == t->rcv_nxt) {
        t->rcv_nxt++; t->fin = 1;
        send_seg(t, TCP_ACK, 0, 0, t->snd_nxt);
    }
}

int tcp_connect(u32 ip, u16 port)
{
    struct tcb *t = 0; int id = -1;
    for (int i = 0; i < NSOCK; i++) if (socks[i].state == TS_FREE) { t = &socks[i]; id = i; break; }
    if (!t) return -1;
    memset(t, 0, sizeof *t);
    t->rip = ip; t->rport = port; t->lport = next_port++;
    t->snd_una = t->snd_nxt = timer_ticks() * 64000u + 12345u;          /* initial sequence number: NOT random. See the security notes. */
    t->state = TS_SYN_SENT;
    u32 iss = t->snd_nxt;
    t->snd_nxt++;
    for (int tries = 0; tries < 4; tries++) {
        send_seg(t, TCP_SYN, 0, 0, iss);
        for (int k = 0; k < 100 && t->state == TS_SYN_SENT; k++) task_sleep(1);
        if (t->state == TS_ESTABLISHED) return id;
        if (t->state == TS_CLOSED) break;
    }
    t->state = TS_FREE;
    return -1;
}

int tcp_write(int s, const void *buf, u32 n)
{
    struct tcb *t = &socks[s];
    const u8 *p = buf;
    u32 done = 0;
    while (done < n) {
        if (t->state != TS_ESTABLISHED) return -1;
        u32 c = n - done < MSS ? n - done : MSS, seq = t->snd_nxt;
        t->snd_nxt += c;
        int acked = 0;
        for (int tries = 0; tries < 6 && !acked; tries++) {              /* send, wait for the ACK, retransmit on timeout */
            send_seg(t, TCP_PSH | TCP_ACK, p + done, c, seq);
            for (int k = 0; k < 100; k++) {
                if ((i32)(t->snd_una - (seq + c)) >= 0) { acked = 1; break; }
                if (t->state != TS_ESTABLISHED) return -1;
                task_sleep(1);
            }
        }
        if (!acked) { t->state = TS_CLOSED; return -1; }
        done += c;
    }
    return (int)n;
}

int tcp_read(int s, void *buf, u32 n)
{
    struct tcb *t = &socks[s];
    for (int k = 0; k < 3000; k++) {                                     /* give up after 30 s of silence */
        if (t->count) {
            u32 c = 0;
            while (c < n && t->count) { ((u8 *)buf)[c++] = t->rx[t->tail]; t->tail = (t->tail + 1) % RXSZ; t->count--; }
            return (int)c;
        }
        if (t->reset) return -1;
        if (t->fin) return 0;
        task_sleep(1);
    }
    return -1;
}

void tcp_close(int s)
{
    struct tcb *t = &socks[s];
    if (t->state == TS_ESTABLISHED) {
        u32 seq = t->snd_nxt++;
        send_seg(t, TCP_FIN | TCP_ACK, 0, 0, seq);
        for (int k = 0; k < 50 && (i32)(t->snd_una - t->snd_nxt) < 0 && !t->reset; k++) task_sleep(1);
    }
    t->state = TS_FREE;
}
