#pragma once
#include "types.h"

#define htons(x) ((u16)__builtin_bswap16(x))
#define ntohs(x) ((u16)__builtin_bswap16(x))
#define htonl(x) ((u32)__builtin_bswap32(x))
#define ntohl(x) ((u32)__builtin_bswap32(x))
#define IP4(a, b, c, d) (((u32)(a) << 24) | ((u32)(b) << 16) | ((u32)(c) << 8) | (u32)(d))   /* host order */

struct eth_hdr { u8 dst[6], src[6]; u16 type; } __attribute__((packed));
struct arp_pkt { u16 htype, ptype; u8 hlen, plen; u16 op; u8 sha[6]; u32 spa; u8 tha[6]; u32 tpa; } __attribute__((packed));
struct ip_hdr  { u8 ver_ihl, tos; u16 len, id, frag; u8 ttl, proto; u16 csum; u32 src, dst; } __attribute__((packed));
struct icmp_hdr { u8 type, code; u16 csum, id, seq; } __attribute__((packed));
struct udp_hdr { u16 sport, dport, len, csum; } __attribute__((packed));
struct tcp_hdr { u16 sport, dport; u32 seq, ack; u16 off_flags, win, csum, urg; } __attribute__((packed));

#define ETH_ARP 0x0806
#define ETH_IP  0x0800
#define IPPROTO_ICMP 1
#define IPPROTO_TCP  6
#define IPPROTO_UDP  17
#define TCP_FIN 0x01
#define TCP_SYN 0x02
#define TCP_RST 0x04
#define TCP_PSH 0x08
#define TCP_ACK 0x10

extern u32 net_our_ip;                                   /* host byte order */
void net_init(void);                                     /* start the NIC, ARP, and the receive thread */
u16  net_checksum(const void *data, u32 len, u32 initial);
int  net_in_rx_thread(void);

/* IPv4 */
int  ip_send(u32 dst, u8 proto, const void *payload, u32 len);          /* resolves the next hop with ARP (may block) */
int  ip_send_mac(u32 dst, const u8 *dstmac, u8 proto, const void *payload, u32 len);

/* ARP */
int  arp_resolve(u32 ip, u8 mac[6]);                     /* 0 ok; blocks up to ~2 s unless called from the rx thread */

/* ICMP and UDP */
int  net_ping(u32 ip, u32 timeout_ticks);                /* round trip in ms, or -1 */
typedef void (*udp_handler)(u32 src_ip, const u8 *src_mac, u16 sport, const u8 *data, u32 len);
void udp_bind(u16 port, udp_handler fn);
int  udp_send(u32 dst, u16 dport, u16 sport, const void *data, u32 len);
int  udp_reply(u32 dst, const u8 *dstmac, u16 dport, u16 sport, const void *data, u32 len);

/* TCP (client only) */
int  tcp_connect(u32 ip, u16 port);                      /* socket id or -1 */
int  tcp_write(int sock, const void *buf, u32 n);
int  tcp_read(int sock, void *buf, u32 n);               /* 0 = peer closed, -1 = error */
void tcp_close(int sock);
void tcp_input(const struct ip_hdr *ip, const u8 *seg, u32 len);
