/*
*********************************************************************************************************
*
*   模块名称 : 以太网应用任务
*   文件名称 : gd_app_netxduo.c
*   版    本 : V1.0
*   说    明 : 以太网创建等接口.
*
*   修改记录 :
*       版本号  日期         作者        说明
*       V1.0    2022-03-04 gongdivip   正式发布
*       V1.1
*
*   Copyright (C), 2022-2033
*
*********************************************************************************************************
*/
#include "gd_app_netxduo.h"

/*
*********************************************************************************************************
*                                               变量
*********************************************************************************************************
*/
UCHAR ucaEthRecvBuf[1024];

__IO uint8_t ucSocketAppNeedConnect = _false_;
__IO uint8_t ucSocketPadNeedConnect = _false_;
__IO uint8_t ucSocketDebugNeedConnect = _false_;

__IO uint8_t ucEthPingAppError = 0;
__IO uint8_t ucEthPingPadError = 0;
__IO uint8_t ucEthPingDebugError = 0;

extern __IO uint8_t  g_ucDM9162LinkStatus; /* 以太网连接状态，0和1都表示初始临时状态，2表示连接上，3表示断开 */

/*
*********************************************************************************************************
*                                               函数
*********************************************************************************************************
*/
extern VOID nx_driver_stm32h7xx(NX_IP_DRIVER *driver_req_ptr);
extern TX_THREAD *netx_thread_ptr;

#define PRINT_DATA(addr, port, data)        do {                                            \
                                                  printf("[%lu.%lu.%lu.%lu:%u] -> '%s' \r\n", \
                                                  (addr >> 24) & 0xff,                      \
                                                  (addr >> 16) & 0xff,                      \
                                                  (addr >> 8) & 0xff,                       \
                                                  (addr & 0xff), port, data);               \
                                               } while(0)

/*
*********************************************************************************************************
*                                       NetX任务和通信组件
*********************************************************************************************************
*/
/* Define the NetX object control blocks...  */
NX_PACKET_POOL pool_0;
NX_IP          ip_0;

/* 数据包内存池 */
#define PACKET_SIZE         3*1536
#define NX_PACKET_POOL_SIZE ((PACKET_SIZE + sizeof(NX_PACKET)) * 20)
ULONG packet_pool_area[NX_PACKET_POOL_SIZE / 4 + 4];

/* ARP缓存 */
ULONG arp_space_area[512 / sizeof(ULONG)];

/* 优先级设置 */
#define  APP_CFG_TASK_NETX_PRIO                             2u
#define  APP_CFG_TASK_NETX_STK_SIZE                      4096u
static uint64_t AppTaskNetXStk[APP_CFG_TASK_NETX_STK_SIZE / 8];

NX_TCP_SOCKET gd_TCPSocketApp;
NX_TCP_SOCKET gd_TCPSocketPad;
NX_TCP_SOCKET gd_TCPSocketDebug;

/*
*********************************************************************************************************
*   函 数 名: DisconnectCallbackApp
*   功能说明: 服务器端口断开时，将进入回调函数
*   形    参: 无
*   返 回 值: 无
*********************************************************************************************************
*/
static void DisconnectCallbackApp(NX_TCP_SOCKET *socket_ptr)
{
	log_info("%s --> DisconnectCallback App.", __func__);

	if((ucSocketAppNeedConnect == _false_) && (g_ucDM9162LinkStatus != 3))
	{
		ucSocketAppNeedConnect = _true_;

		nx_tcp_socket_disconnect(&gd_TCPSocketApp, 200);
	}
}

static void UrgentDataCallbackApp(NX_TCP_SOCKET *socket_ptr)
{
	log_info("%s --> UrgentDataCallback App.", __func__);
}

/*
*********************************************************************************************************
*   函 数 名: DisconnectCallbackPad
*   功能说明: 服务器端口断开时，将进入回调函数
*   形    参: 无
*   返 回 值: 无
*********************************************************************************************************
*/
static void DisconnectCallbackPad(NX_TCP_SOCKET *socket_ptr)
{
	log_info("%s --> DisconnectCallback Pad.", __func__);

	if((ucSocketPadNeedConnect == _false_) && (g_ucDM9162LinkStatus != 3))
	{
		ucSocketPadNeedConnect = _true_;

		nx_tcp_socket_disconnect(&gd_TCPSocketPad, 200);
	}
}

static void UrgentDataCallbackPad(NX_TCP_SOCKET *socket_ptr)
{
	log_info("%s --> UrgentDataCallback Pad.", __func__);
}

/*
*********************************************************************************************************
*   函 数 名: DisconnectCallbackDebug
*   功能说明: 服务器端口断开时，将进入回调函数
*   形    参: 无
*   返 回 值: 无
*********************************************************************************************************
*/
static void DisconnectCallbackDebug(NX_TCP_SOCKET *socket_ptr)
{
	log_info("%s --> DisconnectCallback Debug.", __func__);

	if((ucSocketDebugNeedConnect == _false_) && (g_ucDM9162LinkStatus != 3))
	{
		ucSocketDebugNeedConnect = _true_;
		nx_tcp_socket_disconnect(&gd_TCPSocketDebug, 200);
	}
}

static void UrgentDataCallbackDebug(NX_TCP_SOCKET *socket_ptr)
{
	log_info("%s --> UrgentDataCallback Debug.", __func__);
}

/*
*********************************************************************************************************
*   函 数 名: gd_tcp_receive_notify
*   功能说明: 接收回调函数
*   形    参: 无
*   返 回 值: 无
*********************************************************************************************************
*/
static void gd_tcp_receive_notify(NX_TCP_SOCKET *socket_ptr)
{
	UINT ret_tx;
	NX_PACKET *RecPacket;
	ULONG peer_ip_address; /* 存储远程服务器IP地址 */
	ULONG peer_port;       /* 存储远程服务器端口号 */
	ULONG bytes_read;      /* 接收到的数据大小 */

	TX_MEMSET(ucaEthRecvBuf, '\0', sizeof(ucaEthRecvBuf));

	nx_tcp_socket_receive(socket_ptr,       /* TCP Socket控制块 */
	                      &RecPacket,       /* 接收到的数据包 */
	                      NX_WAIT_FOREVER); /* 永久等待 */

	/* 获取客户端的IP地址和端口 */
	nx_tcp_socket_peer_info_get(socket_ptr,       /* TCP Socket控制块 */
	                            &peer_ip_address, /* 远程IP地址 */
	                            &peer_port);      /* 远程端口号 */

	/* 获取客户端发来的数据 */
	nx_packet_data_retrieve(RecPacket,         /* 接收到的数据包 */
	                        &ucaEthRecvBuf[1], /* 解析出数据 */
	                        &bytes_read);      /* 数据大小 */

	/* 释放数据包 */
	nx_packet_release(RecPacket);

#if 0
	if(g_tPrintfFlg.bEthRecv == _true_)
	{
		/* 以下内容为以太网发送数据 */
		gd_EthSendData(&gd_TCPSocketDebug, (void *) &ucaEthRecvBuf[1], bytes_read);
//		PRINT_DATA(peer_ip_address, (unsigned int) peer_port, &ucaEthRecvBuf[1]);  /* 打印接收到数据 */
	}
#endif

	if(socket_ptr == &gd_TCPSocketPad)
	{	
		if((bytes_read > 0) && (bytes_read < 65))   /* 如果接收到的以太网数据大小超过64字节，表示数据错误 */
		{
			ucaEthRecvBuf[0] = (uint8_t) bytes_read;

			ret_tx = tx_queue_send(&QueueEthRecv, ucaEthRecvBuf, TX_NO_WAIT);
			if(ret_tx != TX_SUCCESS)
			{
				log_error("gd_tcp_receive_notify --> QueueEthRecv send error! code = 0x%.2X.", ret_tx);
			}
		}
		else
		{
			log_error("gd_tcp_receive_notify --> Eth receive data bytes is error.");
		}
	}
}

/*
*********************************************************************************************************
*   函 数 名: gd_eth_robot
*   功能说明: 创建机器人SOCKET客户端
*   形    参: 无
*   返 回 值: 无
*********************************************************************************************************
*/
void gd_eth_robot(void)
{
	UINT ret_netx;

#if 1 /* gd_TCPSocketApp */
	/* 创建TCP Socket */
	ret_netx = nx_tcp_socket_create(&ip_0,                   /* IP实例控制块 */
	                                &gd_TCPSocketApp,        /* TCP控制块 */
	                                "gd_TCPSocketApp",       /* TCP Socket名 */
	                                NX_IP_NORMAL,            /* IP服务类型 */
	                                NX_FRAGMENT_OKAY,        /* 使能IP分段 */
	                                NX_IP_TIME_TO_LIVE,      /* 指定一个 8 位的值，用于定义此数据包在被丢弃之前可通过的路由器数目 */
	                                1024,                    /* TCP Socket接收队列中允许的最大字节数 */
	                                UrgentDataCallbackApp, /* 用于在接收流中检测到紧急数据时调用的回调函数 */
	                                DisconnectCallbackApp); /* TCP Socket另一端发出断开连接时调用的回调函数 */
	if(ret_netx == NX_SUCCESS)
		log_info("%s --> gd_TCPSocketApp Create Ok.", __func__);
	else
		log_error("%s --> gd_TCPSocketApp Create Error! Code = %.2X.", __func__, ret_netx);

	/* 绑定本地端口 NX_ANY_PORT—随机搜索1个可用端口 */
	ret_netx =  nx_tcp_client_socket_bind(&gd_TCPSocketApp, NX_ANY_PORT, NX_WAIT_FOREVER);
	if(ret_netx == NX_SUCCESS)
		log_info("%s --> gd_TCPSocketApp Port Bind Ok.", __func__);
	else
		log_error("%s --> gd_TCPSocketApp Port Bind Error! Code = %.2X.", __func__, ret_netx);

	/* 注册接收回调函数 */
	nx_tcp_socket_receive_notify(&gd_TCPSocketApp, gd_tcp_receive_notify);
#endif

#if 1 /* gd_TCPSocketPad */
	/* 创建TCP Socket */
	ret_netx = nx_tcp_socket_create(&ip_0,                   /* IP实例控制块 */
	                                &gd_TCPSocketPad,        /* TCP控制块 */
	                                "gd_TCPSocketPad",       /* TCP Socket名 */
	                                NX_IP_NORMAL,            /* IP服务类型 */
	                                NX_FRAGMENT_OKAY,        /* 使能IP分段 */
	                                NX_IP_TIME_TO_LIVE,      /* 指定一个 8 位的值，用于定义此数据包在被丢弃之前可通过的路由器数目 */
	                                1024,                    /* TCP Socket接收队列中允许的最大字节数 */
	                                UrgentDataCallbackPad, /* 用于在接收流中检测到紧急数据时调用的回调函数 */
	                                DisconnectCallbackPad); /* TCP Socket另一端发出断开连接时调用的回调函数 */
	if(ret_netx == NX_SUCCESS)
		log_info("%s --> gd_TCPSocketPad Create Ok.", __func__);
	else
		log_error("%s --> gd_TCPSocketPad Create Error! Code = %.2X.", __func__, ret_netx);

	/* 绑定本地端口 NX_ANY_PORT—随机搜索1个可用端口 */
	ret_netx =  nx_tcp_client_socket_bind(&gd_TCPSocketPad, NX_ANY_PORT, NX_WAIT_FOREVER);
	if(ret_netx == NX_SUCCESS)
		log_info("%s --> gd_TCPSocketPad Port Bind Ok.", __func__);
	else
		log_error("%s --> gd_TCPSocketPad Port Bind Error! Code = %.2X.", __func__, ret_netx);

	/* 注册接收回调函数 */
	nx_tcp_socket_receive_notify(&gd_TCPSocketPad, gd_tcp_receive_notify);
#endif
	
#if 1 /* gd_TCPSocketDebug */
	/* 创建TCP Socket */
	ret_netx = nx_tcp_socket_create(&ip_0,                   /* IP实例控制块 */
	                                &gd_TCPSocketDebug,      /* TCP控制块 */
	                                "gd_TCPSocketDebug",     /* TCP Socket名 */
	                                NX_IP_NORMAL,            /* IP服务类型 */
	                                NX_FRAGMENT_OKAY,        /* 使能IP分段 */
	                                NX_IP_TIME_TO_LIVE,      /* 指定一个 8 位的值，用于定义此数据包在被丢弃之前可通过的路由器数目 */
	                                1024,                    /* TCP Socket接收队列中允许的最大字节数 */
	                                UrgentDataCallbackDebug, /* 用于在接收流中检测到紧急数据时调用的回调函数 */
	                                DisconnectCallbackDebug); /* TCP Socket另一端发出断开连接时调用的回调函数 */
	if(ret_netx == NX_SUCCESS)
		log_info("%s --> gd_TCPSocketDebug Create Ok.", __func__);
	else
		log_error("%s --> gd_TCPSocketDebug Create Error! Code = %.2X.", __func__, ret_netx);

	/* 绑定本地端口 NX_ANY_PORT—随机搜索1个可用端口 */
	ret_netx =  nx_tcp_client_socket_bind(&gd_TCPSocketDebug, NX_ANY_PORT, NX_WAIT_FOREVER);
	if(ret_netx == NX_SUCCESS)
		log_info("%s --> gd_TCPSocketDebug Port Bind Ok.", __func__);
	else
		log_error("%s --> gd_TCPSocketDebug Port Bind Error! Code = %.2X.", __func__, ret_netx);

	/* 注册接收回调函数 */
	nx_tcp_socket_receive_notify(&gd_TCPSocketDebug, gd_tcp_receive_notify);
#endif
}

/*
*********************************************************************************************************
*   函 数 名: gd_netx_config
*   功能说明: 初始化NetX，配置参数
*   形    参: 无
*   返 回 值: -1：失败
*              0：成功
*********************************************************************************************************
*/
int8_t gd_netx_config(void)
{
	uint8_t status = 0;

	/* 初始化NetX */
	nx_system_initialize();

	/* 创建内存池 */
	status =  nx_packet_pool_create(&pool_0,                                        /* 内存池控制块 */
	                                "NetX Main Packet Pool",                        /* 内存池名 */
	                                1536,                                    /* 内存池每个数据包大小，单位字节此值必须至少为 40 个字节，并且还必须可以被 4 整除 */
	                                (ULONG *)(((int) packet_pool_area + 15) & ~15),    /* 内存池地址，此地址必须ULONG对齐 */
	                                NX_PACKET_POOL_SIZE);                           /* 内存池大小 */
	/* 检测创建是否失败 */
	if(status) 
		return -1;

	/* 例化本地IP */
	status = nx_ip_create(&ip_0,                    /* IP实例控制块 */
	                      "NetX IP Instance 0",    /* IP实例名 */
	                      IP_ADDRESS_LOCAL,        /* IP地址   0x76766465(118.118.100.101) */
	                      0xFFFFFF00UL,            /* 子网掩码 0xFFFFFF00(255.255.255.0) */
	                      &pool_0,                 /* 内存池 */
	                      nx_driver_stm32h7xx,     /* 网卡驱动 */
	                      (UCHAR *) AppTaskNetXStk, /* IP任务栈地址 */
	                      sizeof(AppTaskNetXStk),  /* IP任务栈大小，单位字节 */
	                      APP_CFG_TASK_NETX_PRIO); /* IP任务优先级 */
	/* 检测例化是否失败 */
	if(status) 
		return -2;

	/* 设置默认网关IP地址 */
	status = nx_ip_gateway_address_set(&ip_0, IP_GATEWAY_ADDRESS_LOCAL);

	/* 使能ARP，并提供ARP缓存 */
	status =  nx_arp_enable(&ip_0,                     /* IP实例控制块 */
	                        (void *)arp_space_area, /* ARP缓存地址 */
	                        sizeof(arp_space_area));  /* 每个 ARP 条目均为 52 个字节，因此，ARP 条目总数是52字节整数倍 */

	/* 使能fragment */
	status = nx_ip_fragment_enable(&ip_0);
	/* 检测使能成功 */
	if(status) 
		return -3;

	/* 使能ICMP */
	status = nx_icmp_enable(&ip_0);
	/* 检测使能成功 */
	if(status) 
		return -4;

	/* 使能TCP */
	status = nx_tcp_enable(&ip_0);
	/* 检测使能成功 */
	if(status) 
		return -5;

	/* 使能UDP  */
	status = nx_udp_enable(&ip_0);
	/* 检测使能成功 */
	if(status) 
		return -6;

	return 0;
}

/*
*********************************************************************************************************
*   函 数 名: gd_EthSendData
*   功能说明: 发送以太网数据
*   形    参: 无
*   返 回 值: 无
*********************************************************************************************************
*/
int8_t gd_EthSendData(NX_TCP_SOCKET * _socket_ptr, VOID *_data_start, uint32_t _data_size)
{
	UINT ret_netx;
	ULONG socket_state;
	ULONG length;
	NX_PACKET *TraPacket;

	/* 获取socket状态 */
	nx_tcp_socket_info_get(_socket_ptr, NULL, NULL, NULL, NULL, NULL, NULL, NULL, &socket_state, NULL, NULL, NULL);
	if(socket_state != NX_TCP_ESTABLISHED)
		return -1;

	/* 申请发送数据包 */
	ret_netx = nx_packet_allocate(&pool_0, &TraPacket, NX_TCP_PACKET, NX_WAIT_FOREVER);  // NX_WAIT_FOREVER
	if(ret_netx != NX_SUCCESS)
	{
		log_error("gd_eth_robot_send --> nx_packet_allocate error! code = 0x%.2X.", ret_netx);
		return -2;
	}

	/*将要发送的数据附加到TraPacket */
	ret_netx = nx_packet_data_append(TraPacket, (VOID *) _data_start, _data_size, &pool_0, NX_WAIT_FOREVER);  /* TX_WAIT_FOREVER */
	if(ret_netx != NX_SUCCESS)
	{
		log_error("gd_eth_robot_send --> nx_packet_data_append error! code = 0x%.2X.", ret_netx);
		return -3;
	}

#if 1
	ret_netx = nx_packet_length_get(TraPacket, &length);
	if(ret_netx || (length != _data_size))
	{
		log_error("gd_eth_robot_send --> nx_packet_length_get error! code = 0x%.2X.", ret_netx);
		return -4;
	}
#endif

	/* 发送数据，注意发送后，此函数会释放数据包 */
	ret_netx =  nx_tcp_socket_send(_socket_ptr, TraPacket, NX_WAIT_FOREVER); // NX_WAIT_FOREVER
	if(ret_netx != NX_SUCCESS)
	{
		log_error("gd_eth_robot_send --> nx_tcp_socket_send error! code = 0x%.2X.", ret_netx);
		nx_packet_release(TraPacket);
		return -5;
	}

	return 0;
}

/****************************************************************************
* 名    gd_InitEthCtrl
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：无
****************************************************************************/
void gd_InitEthCtrl(void)
{
	/* 
		PA6 — 以太网硬件复位
	*/
	GPIO_InitTypeDef  GPIO_InitStruct;

	__HAL_RCC_GPIOA_CLK_ENABLE();
	
	GPIO_InitStruct.Pin   = GPIO_PIN_6;
	GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull  = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
	
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);
	bsp_DelayMS(100);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_SET);	
}

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
