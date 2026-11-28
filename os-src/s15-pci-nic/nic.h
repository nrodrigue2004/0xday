#pragma once
#include "types.h"
int  nic_init(void);                                  /* 0 ok; finds and starts the RTL8139 */
void nic_mac(u8 mac[6]);
int  nic_send(const void *frame, u32 len);            /* raw Ethernet frame, no CRC; 0 ok */
int  nic_recv(void *buf, u32 max);                    /* length of next frame, 0 if none (polling) */
