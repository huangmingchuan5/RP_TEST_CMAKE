/*
 * nx_user.h —— NetXDUO 配置（L431：256KB Flash / 48KB RAM）
 *
 * L431 没有片上以太网 MAC，目前协议栈以回环(loopback)自测为主；
 * 关闭 IPv6 以节省 Flash/RAM，保留 IPv4 / ARP / ICMP / UDP / TCP 能力。
 */
#ifndef __NX_USER_H__
#define __NX_USER_H__

#define NX_DISABLE_IPV6

/* 后续接真实网卡时，如需 DHCP/DNS 直接调用对应 API 即可 */

#endif /* __NX_USER_H__ */
