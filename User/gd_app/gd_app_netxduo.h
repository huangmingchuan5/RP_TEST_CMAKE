#ifndef __GD_APP_ETH_ROBOT_H
#define __GD_APP_ETH_ROBOT_H

#include "includes.h"
#include "stm32h7xx_hal.h"

#define MACAddr0    0x00
#define MACAddr1    0x11
#define MACAddr2    0x83
#define MACAddr3    0x45
#define MACAddr4    0x26
#define MACAddr5    0x20

/* 本地IP地址 */
#define IP_ADDRESS_LOCAL           IP_ADDRESS(192, 168, 2, 132)
/* 本地默认网关IP地址 */
#define IP_GATEWAY_ADDRESS_LOCAL   IP_ADDRESS(192, 168, 2, 1)

/* 远程服务器端口和IP（GPU）*/
#define TCP_APP_SERVER_PORT        22224
#define TCP_APP_SERVER_ADDRESS     IP_ADDRESS(192, 168, 2, 220) /* 102 */

/* 远程服务器端口和IP（PAD）*/
#define TCP_PAD_SERVER_PORT        33333
#define TCP_PAD_SERVER_ADDRESS     IP_ADDRESS(192, 168, 2, 220) /* 101 */

/* 远程服务器端口和IP（DEBUG） */
#define TCP_DEBUG_SERVER_PORT      6030
#define TCP_DEBUG_SERVER_ADDRESS   IP_ADDRESS(192, 168, 2, 220)

extern NX_IP ip_0;
extern NX_PACKET_POOL pool_0;

extern NX_TCP_SOCKET gd_TCPSocketApp;
extern NX_TCP_SOCKET gd_TCPSocketPad;
extern NX_TCP_SOCKET gd_TCPSocketDebug;

extern __IO uint8_t ucSocketAppNeedConnect;
extern __IO uint8_t ucSocketPadNeedConnect;
extern __IO uint8_t ucSocketDebugNeedConnect;

extern __IO uint8_t ucEthPingAppError;
extern __IO uint8_t ucEthPingPadError;
extern __IO uint8_t ucEthPingDebugError;

/*****************************************************************************

                                 配置引脚宏定义

******************************************************************************/

/*****************************************************************************

                                  内部配置函数

******************************************************************************/
static void DisconnectCallbackApp(NX_TCP_SOCKET *socket_ptr);
static void UrgentDataCallbackApp(NX_TCP_SOCKET *socket_ptr);
static void DisconnectCallbackPad(NX_TCP_SOCKET *socket_ptr);
static void UrgentDataCallbackPad(NX_TCP_SOCKET *socket_ptr);
static void DisconnectCallbackDebug(NX_TCP_SOCKET *socket_ptr);
static void UrgentDataCallbackDebug(NX_TCP_SOCKET *socket_ptr);

static void gd_tcp_receive_notify(NX_TCP_SOCKET *socket_ptr);

/*****************************************************************************

                                  外部调用函数

******************************************************************************/
int8_t gd_netx_config(void);
void gd_eth_robot(void);
int8_t gd_EthSendData(NX_TCP_SOCKET *socket_ptr, VOID *_data_start, uint32_t _data_size);
void gd_InitEthCtrl(void);

#endif /* __GD_APP_ETH_ROBOT_H */

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
