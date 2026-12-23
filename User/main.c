/*
*********************************************************************************************************
*
*	模块名称 : ThreadX
*	文件名称 : mian.c
*	版    本 : V0.0.1
*	说    明 : 皮带回收装备主板程序
*
*	修改记录 :
*      版本号      日期        作者       说明
*       V0.1    2025-09-13   gongdivip    1. STM32H7xx HAL Driver version number V1.9.0
*                                         2. ThreadX内核 V6.4.0
*                                         3. NetXDUO组件 V6.4.0
*                                         4. FileX组件   V6.4.0
*                                         5. Lua组件     V5.4.6
*
*   Copyright (C), 2022-2033
*
*********************************************************************************************************
*/
#include "includes.h"


/* 定义 工程 版本号 */
#define __ECONTROLLER_APP_VERSION		            "V0.0.1"

/*
*********************************************************************************************************
*                                 任务优先级，数值越小优先级越高
*********************************************************************************************************
*/
#define APP_CFG_TASK_START_PRIO                          1u

/* 以太网 */
#define APP_CFG_TASK_ETH_PRIO                            3u
#define APP_CFG_TASK_ETH_RECV_PRIO                       4u
#define APP_CFG_TASK_PHY_CHECK_PRIO                      5u
#define APP_CFG_TASK_ETH_LINK_PRIO                       6u



#define APP_CFG_TASK_UART_RECV_PRIO                      8u

/*
*********************************************************************************************************
*                                    任务栈大小，单位字节
*********************************************************************************************************
*/
#define APP_CFG_TASK_START_STK_SIZE                    4096u

/* 以太网 */
#define APP_CFG_TASK_ETH_STK_SIZE                      4096u
#define APP_CFG_TASK_ETH_RECV_STK_SIZE                 4096u
#define APP_CFG_TASK_PHY_CHECK_STK_SIZE                4096u
#define APP_CFG_TASK_ETH_LINK_STK_SIZE                 4096u

#define APP_CFG_TASK_UART_RECV_STK_SIZE                4096u

/*
*********************************************************************************************************
*                                            任务定义变量
*********************************************************************************************************
*/
static TX_THREAD AppTaskStartTCB;
static uint64_t AppTaskStartStk[APP_CFG_TASK_START_STK_SIZE / 8];

/* 以太网 */
static TX_THREAD AppTaskEthTCB;
static uint64_t AppTaskEthStk[APP_CFG_TASK_ETH_STK_SIZE / 8];

static TX_THREAD AppTaskEthRecvTCB;
static uint64_t AppTaskEthRecvStk[APP_CFG_TASK_ETH_RECV_STK_SIZE / 8];

static TX_THREAD AppTaskPhyCheckTCB;
static uint64_t AppTaskPhyCheckStk[APP_CFG_TASK_PHY_CHECK_STK_SIZE / 8];

static TX_THREAD AppTaskEthLinkTCB;
static uint64_t AppTaskEthLinkStk[APP_CFG_TASK_ETH_LINK_STK_SIZE / 8];

/* 串口接收 */
static TX_THREAD AppTaskUartRecvTCB;
static uint64_t AppTaskUartRecvStk[APP_CFG_TASK_UART_RECV_STK_SIZE / 8];

/*
*******************************************************************************************************
*                                           内核通信机制定义
*******************************************************************************************************
*/
/* 信号量 */
TX_MUTEX     AppPrintfSemp; /* 用于printf互斥 */

/* 计数信号量 */
TX_SEMAPHORE SemIsSend; /* */

/* 事件标志组 */
TX_EVENT_FLAGS_GROUP EventGroupIwdg;       /* 软件看门狗喂狗 */

/* 消息队列 */
TX_QUEUE QueueEthRecv;                                                                                /* 以太网数据接收队列 */
#define  QueueEthRecvMessageSize           16                                                         /* 每次消息队列发送的数据大小，单位32bit，范围1-16，最大64字节 */
#define  QueueEthRecvMessageNumbs          10                                                         /* 消息队列个数 */
#define  QueueEthRecvQueueSize             (QueueEthRecvMessageSize * 4 * QueueEthRecvMessageNumbs)   
uint8_t  QueueEthRecvBuf[QueueEthRecvQueueSize];                                                      /* 定义以太网数据接收队列缓冲区 */

TX_QUEUE QueueUartRecv;                                                                               /* 串口数据接收队列 */
#define  QueueUartRecvMessageSize           1                                                         /* 每次消息队列发送的数据大小，单位32bit，范围1-16，最大64字节 */
#define  QueueUartRecvMessageNumbs         20                                                         /* 消息队列个数 */
#define  QueueUartRecvQueueSize            (QueueUartRecvMessageSize * 4 * QueueUartRecvMessageNumbs)
uint8_t  QueueUartRecvBuf[QueueUartRecvQueueSize];                                                    /* 定义串口数据接收队列缓冲区 */

/*
*********************************************************************************************************
*                                               函数声明
*********************************************************************************************************
*/
/* 任务函数 */
static void AppTaskStart(ULONG thread_input);

static void AppTaskEth(ULONG thread_input);      /* 以太网应用任务 */
static void AppTaskEthRecv(ULONG thread_input);  /* 以太网数据接收与解析处理任务 */
static void AppTaskPhyCheck(ULONG thread_input); /* 检查网线插入情况 */
static void AppTaskEthLink(ULONG thread_input);  /* 连接远程服务器 */

static void AppTaskUartRecv(ULONG thread_input); /* 串口数据接收与解析处理任务 */

/* 应用函数 */
static int8_t gd_ParseEthRecvData(uint8_t *_ucData, uint32_t _ulBytes); /* 以太网数据解析与处理 */
static int8_t gd_ParseUartDebug(uint8_t *_ucData, uint32_t _ulBytes);   /* 解析调试串口接收的数据并执行相应功能 */

static void AppTaskCreate(void);              /* 创建任务 */
static void AppObjCreate(void);               /* 创建任务通讯机制 */
static void App_Printf(const char *fmt, ...); /* 线程安全的printf方式 */
static void DispTaskInfo(void);               /* 将ThreadX任务信息通过串口打印出来 */


/*
*******************************************************************************************************
*                                            变量
*******************************************************************************************************
*/
__IO double OSCPUUsage; /* CPU百分比 */
__IO uint8_t g_ucDM9162LinkStatus = 0; /* 以太网连接状态，0和1都表示初始临时状态，2表示连接上，3表示断开 */

/* 调试打印选择标志位 */
PrintfFlg_T g_tPrintfFlg = {0};

__attribute__((aligned(8)))     uint8_t AD7768_RevBuf1[30009];

uint8_t  flag = 0x00;
uint64_t sendnum0 = 0;

/*
*********************************************************************************************************
*	函 数 名: main
*	功能说明: 标准c程序入口。
*	形    参: 无
*	返 回 值: 无
*********************************************************************************************************
*/
int main(void)
{
	/* HAL库，MPU，Cache，时钟等系统初始?*/
	System_Init();

	/* 内核开启前关闭HAL的时间基准 */
	HAL_SuspendTick();

	/* 进入ThreadX内核 */
	tx_kernel_enter();

	while(1);
}

/*
*********************************************************************************************************
*	函 数 名: tx_application_define
*	功能说明: ThreadX专用的任务创建，通信组件创建函数
*	形    参: first_unused_memory  未使用的地址空间
*	返 回 值: 无
*********************************************************************************************************
*/
void  tx_application_define(void *first_unused_memory)
{
	/*
	   此函数仅用于实现启动任务，其它任务在函数AppTaskCreate里面创建。
	*/
	/**************创建启动任务*********************/
	tx_thread_create(&AppTaskStartTCB,              /* 任务控制块地址 */
	                 "App Task Start",              /* 任务名 */
	                 AppTaskStart,                  /* 启动任务函数地址 */
	                 0,                             /* 传递给任务的参数 */
	                 &AppTaskStartStk[0],            /* 堆栈基地址 */
	                 APP_CFG_TASK_START_STK_SIZE,    /* 堆栈空间大小 */
	                 APP_CFG_TASK_START_PRIO,        /* 任务优先级*/
	                 APP_CFG_TASK_START_PRIO,        /* 任务抢占阀值 */
	                 TX_NO_TIME_SLICE,               /* 不开启时间片 */
	                 TX_AUTO_START);                 /* 创建后立即启动 */
}

/*
*********************************************************************************************************
*	函 数 名: AppTaskStart
*	功能说明: 启动任务。
*	形    参: thread_input 是在创建该任务时传递的形参
*	返 回 值: 无
	优 先 级: 1
*********************************************************************************************************
*/
static void AppTaskStart(ULONG thread_input)
{
	EXECUTION_TIME TolTime, IdleTime, deltaTolTime, deltaIdleTime;

	uint8_t ret_tx = 0;
	uint8_t ucCount = 0;
	uint16_t usCRC16 = 0x00;
	
	/* 内核开启后，恢复HAL里的时间基准 */
	HAL_ResumeTick();

	tx_thread_sleep(3000);
	
	gd_InitUsart1(USART1_BAUDRATE); /* 调试 */

	/* 检测CPU ID */
	{
		__IO uint32_t CPU_Sn0, CPU_Sn1, CPU_Sn2;
		CPU_Sn0 = *(__IO uint32_t*)(0x1FF1E800);
		CPU_Sn1 = *(__IO uint32_t*)(0x1FF1E800 + 4);
		CPU_Sn2 = *(__IO uint32_t*)(0x1FF1E800 + 8);

		printf("/*****************************************************************************************************/\r\n");
		printf("                                     Name  : Application(%s)\r\n", __ECONTROLLER_APP_VERSION);
		printf("                                     Date  : %s %s\r\n", __DATE__, __TIME__);
		printf("                                     Anthor: gongdivvip@yeah.net\r\n");
		printf("                                     CPU   : STM32H743IIT6 LQFP176 %dMhz\r\n", SystemCoreClock / 1000000);	//64
		printf("                                     UID   : %08X %08X %08X\r\n", CPU_Sn2, CPU_Sn1, CPU_Sn0);
		printf("/*****************************************************************************************************/\r\n");
	}

	/* START：全局变量初始化 */
	{
		/* AD7768_RevBuf1包头 */
		AD7768_RevBuf1[0]  = 0x7F;		
		AD7768_RevBuf1[1]  = 0xFF;		
		AD7768_RevBuf1[2]  = 0xFF;	
		/* AD7768_RevBuf1包尾 */
		AD7768_RevBuf1[30003]  = 0x80;		
		AD7768_RevBuf1[30004]  = 0x00;		
		AD7768_RevBuf1[30005]  = 0x00;	
		AD7768_RevBuf1[30006]  = 0x80;		
		AD7768_RevBuf1[30007]  = 0x00;		
		AD7768_RevBuf1[30008]  = 0x00;		
//		AD7768_RevBuf1[30009]  = 0x00;				
	}
	/* END：全局变量初始化 */

	/* 外设初始化 */
	gd_bsp_Init();

	/* 创建任务间通信机制 */
	AppObjCreate();

	/* 创建任务 */
	AppTaskCreate();

	/* 计算CPU利用率 */
	IdleTime = _tx_execution_idle_time_total;
	TolTime  = _tx_execution_thread_time_total + _tx_execution_isr_time_total + _tx_execution_idle_time_total;

#if 1
	gd_iwdg_config(IWDG_PRESCALER_64, 3124); /* 看门狗 IWDG 600(1s) 3124(5s) 3750(6s) 超时溢出 */
#else
	gd_iwdg_config(IWDG_PRESCALER_128, 3125); /* 看门狗 IWDG 10s 超时溢出 */
#endif
	
	while(1)
	{
		/* CPU利用率统计 */
		ucCount++;
		if(ucCount == 2)
		{
			ucCount = 0;
			deltaIdleTime = _tx_execution_idle_time_total - IdleTime;
			deltaTolTime  = _tx_execution_thread_time_total + _tx_execution_isr_time_total + _tx_execution_idle_time_total - TolTime;
			OSCPUUsage    = (double)deltaIdleTime / deltaTolTime;
			OSCPUUsage    = 100 - OSCPUUsage * 100;
			IdleTime      = _tx_execution_idle_time_total;
			TolTime       = _tx_execution_thread_time_total + _tx_execution_isr_time_total + _tx_execution_idle_time_total;
		}
		
		WDT_TOGGLE();
		
		gd_iwdg_feed();
		
		/* 软件看门狗喂狗 */
//		ret_tx = tx_event_flags_get(&EventGroupIwdg,
//		                            BIT_ALL,
//		                            TX_AND_CLEAR,
//		                            &ulActualEvents,
//		                            TX_NO_WAIT);
//		if(ret_tx == TX_SUCCESS)
//			if(ulActualEvents == BIT_ALL)
//				gd_iwdg_feed();
		
		tx_thread_sleep(100);
	}
}

/*
*********************************************************************************************************
*   函 数 名: AppTaskEth
*   功能说明: 消息处理，这里用作NetX网络任务处理
*   形    参: thread_input 是在创建该任务时传递的形参
*   返 回 值: 无
    优 先 级: 3
*********************************************************************************************************
*/
static void AppTaskEth(ULONG thread_input)
{
	log_info("into %s.", __func__);

	int8_t ret_gd = 0;
	uint8_t ret_tx = 0;
	
	/* 初始化netX以太网配置 */
	log_info("%s --> Start initializing Ethernet NeXDuo.", __func__);
	ret_gd = gd_netx_config();
	log_info("%s --> End initializing Ethernet NeXDuo(%d).", __func__, ret_gd);

	/* 创建TCP SOCKET、绑定端口号、注册回调函数 */
	log_info("%s --> Start creating TCP Socket.", __func__);
	gd_eth_robot();
	log_info("%s --> End creating TCP Socket.", __func__);

	tx_thread_reset(&AppTaskPhyCheckTCB);
	tx_thread_resume(&AppTaskPhyCheckTCB);

	tx_thread_sleep(5000);	

	while(1)
	{
		ret_tx = tx_semaphore_get(&SemIsSend, TX_WAIT_FOREVER);
		if(ret_tx == TX_SUCCESS)
		{
			/* 发送30010个字节，大约需要5ms的时间 */			
//			log_info("%s --> 1 %ld.", __func__, tx_time_get());
			gd_EthSendData(&gd_TCPSocketApp, AD7768_RevBuf1, 30009);
//			log_info("%s --> 2 %ld.", __func__, tx_time_get());			
			sendnum0++;
		}			
	}
}

/*
*********************************************************************************************************
*   函 数 名: AppTaskEthRecv
*   功能说明: 以太网数据接收与解析处理任务
*   形    参: thread_input 是在创建该任务时传递的形参
*   返 回 值: 无
    优 先 级: 4
*********************************************************************************************************
*/
static void AppTaskEthRecv(ULONG thread_input)
{
	log_info("into %s.", __func__);

	UINT ret_tx;
	int8_t ret_gd;
	uint8_t ucaEthRecvBuf[64] = {0};
	uint8_t ucEthRecvBufBytes = 0;

	while(1)
	{
		ret_tx = tx_queue_receive(&QueueEthRecv, ucaEthRecvBuf, TX_WAIT_FOREVER);
		if(ret_tx == TX_SUCCESS)
		{
#if 0
			App_Printf("\r\n%s --> QueueEthReceive[1] = %d\r\n", __func__, eth_recv_buf[0]);
			for(uint8_t i = 0; i < eth_recv_buf[0] + 1; i++)
				App_Printf("%.2X ", eth_recv_buf[i]);
#endif
			ucEthRecvBufBytes = ucaEthRecvBuf[0];
			ret_gd = gd_ParseEthRecvData(&ucaEthRecvBuf[1], ucEthRecvBufBytes);
			if(ret_gd != 0)
			{
				log_error("%s --> gd_ParseEthRecvData Error(%d).", __func__, ret_gd);
			}

			TX_MEMSET(ucaEthRecvBuf, '\0', 64);
			ucEthRecvBufBytes = 0;
		}
		else if(ret_tx != 0x0A)
		{
			log_error("%s --> QueueEthRecv Receive Error(0x%.2X).", __func__, ret_tx);
		}

	}
}

/*
*********************************************************************************************************
*   函 数 名: AppTaskPhyCheck
*   功能说明: 以太网插拔检查
*   形    参: thread_input 是在创建该任务时传递的形参
*   返 回 值: 无
    优 先 级: 5
*********************************************************************************************************
*/
static void AppTaskPhyCheck(ULONG thread_input)
{
	log_info("into %s.", __func__);

	__IO static uint8_t PHYLinkState = _false_;

	uint8_t ret_nx = 0;

	while(1)
	{
		if(g_tPrintfFlg.bEthPhyLink == _true_)
			log_trace("%s --> Status(2-Up 3-Down)=%d,SocketConnect(0-No 1-YES)=App%d,Pad%d,Debug%d", __func__, g_ucDM9162LinkStatus, ucSocketAppNeedConnect, ucSocketPadNeedConnect, ucSocketDebugNeedConnect);

		switch(g_ucDM9162LinkStatus)
		{
		/* 插拔临时状态，无需处理 */
		case 0:
		case 1:
			break;

		/* 网线插入，创建应用任务 */
		case 2:
			if(PHYLinkState == _false_)
			{
				PHYLinkState = _true_;

				log_info("%s --> PHY Link is up.", __func__);
				ucSocketAppNeedConnect = _true_;
				ucSocketPadNeedConnect = _true_;
				ucSocketDebugNeedConnect = _true_;

				/* 复位应用任务 */
				ret_nx = tx_thread_reset(&AppTaskEthTCB);
				log_info("%s --> 15 0x%.2X.", __func__, ret_nx);
				ret_nx = tx_thread_reset(&AppTaskEthRecvTCB);
				log_info("%s --> 16 0x%.2X.", __func__, ret_nx);
				ret_nx = tx_thread_reset(&AppTaskEthLinkTCB);
				log_info("%s --> 17 0x%.2X.", __func__, ret_nx);

				ret_nx = tx_thread_resume(&AppTaskEthTCB);
				log_info("%s --> 18 0x%.2X.", __func__, ret_nx);
				ret_nx = tx_thread_resume(&AppTaskEthRecvTCB);
				log_info("%s --> 19 0x%.2X.", __func__, ret_nx);
				ret_nx = tx_thread_resume(&AppTaskEthLinkTCB);
				log_info("%s --> 20 0x%.2X.", __func__, ret_nx);
			}
			break;

		/* 网线断开，终止应用任务 */
		case 3:
			if(PHYLinkState == _true_)
			{
				PHYLinkState = _false_;

				log_info("%s --> PHY Link is down.", __func__);

				ucSocketAppNeedConnect = _false_;
				ucSocketPadNeedConnect = _false_;
				ucSocketDebugNeedConnect = _false_;

				ret_nx = nx_tcp_socket_disconnect(&gd_TCPSocketApp, 200);
				log_info("%s --> a 0x%.2X.", __func__, ret_nx);
				ret_nx = nx_tcp_socket_disconnect(&gd_TCPSocketPad, 200);
				log_info("%s --> b 0x%.2X.", __func__, ret_nx);				
				ret_nx = nx_tcp_socket_disconnect(&gd_TCPSocketDebug, 200);
				log_info("%s --> c 0x%.2X.", __func__, ret_nx);

				tx_queue_flush(&QueueEthRecv);

				/* 终止应用任务 */
				ret_nx =  tx_thread_terminate(&AppTaskEthTCB);
				log_info("%s --> 1 0x%.2X.", __func__, ret_nx);
				ret_nx =  tx_thread_terminate(&AppTaskEthRecvTCB);
				log_info("%s --> 2 0x%.2X.", __func__, ret_nx);
				ret_nx =  tx_thread_terminate(&AppTaskEthLinkTCB);
				log_info("%s --> 3 0x%.2X.", __func__, ret_nx);

				/* 断开SOCKET连接、取消绑定、删除创建的SOCKET、删除IP实例、删除内存池 */
				ret_nx = nx_tcp_socket_disconnect(&gd_TCPSocketApp, 200);
				log_info("%s --> 4 0x%.2X.", __func__, ret_nx);
				ret_nx = nx_tcp_socket_disconnect(&gd_TCPSocketPad, 200);
				log_info("%s --> 5 0x%.2X.", __func__, ret_nx);
				ret_nx = nx_tcp_socket_disconnect(&gd_TCPSocketDebug, 200);
				log_info("%s --> 6 0x%.2X.", __func__, ret_nx);

				ret_nx = nx_tcp_client_socket_unbind(&gd_TCPSocketApp);
				log_info("%s --> 7 0x%.2X.", __func__, ret_nx);
				ret_nx = nx_tcp_client_socket_unbind(&gd_TCPSocketPad);
				log_info("%s --> 8 0x%.2X.", __func__, ret_nx);
				ret_nx = nx_tcp_client_socket_unbind(&gd_TCPSocketDebug);
				log_info("%s --> 9 0x%.2X.", __func__, ret_nx);

				ret_nx = nx_tcp_socket_delete(&gd_TCPSocketApp);
				log_info("%s --> 10 0x%.2X.", __func__, ret_nx);
				ret_nx = nx_tcp_socket_delete(&gd_TCPSocketPad);
				log_info("%s --> 11 0x%.2X.", __func__, ret_nx);
				ret_nx = nx_tcp_socket_delete(&gd_TCPSocketDebug);
				log_info("%s --> 12 0x%.2X.", __func__, ret_nx);

				ret_nx = nx_ip_delete(&ip_0);
				log_info("%s --> 13 0x%.2X.", __func__, ret_nx);

				ret_nx = nx_packet_pool_delete(&pool_0);
				log_info("%s --> 14 0x%.2X.", __func__, ret_nx);								
			}
			break;
		default:
			break;
		}

		tx_thread_sleep(2000);
	}
}

/*
*********************************************************************************************************
*   函 数 名: AppTaskEthLink
*   功能说明: 连接远程服务器
*   形    参: thread_input 创建该任务时传递的形参
*   返 回 值: 无
    优 先 级: 6
*********************************************************************************************************
*/
NXD_ADDRESS server_ipv4_address_app;
NXD_ADDRESS server_ipv4_address_pad;
NXD_ADDRESS server_ipv4_address_debug;
static void AppTaskEthLink(ULONG thread_input)
{
	log_info("into %s.", __func__);

	UINT ret_netx;
	uint8_t ret_nx = 0;
	uint8_t TCPSocketApp_LinkFlag = 1;
	uint8_t TCPSocketDebug_LinkFlag = 1;	
	uint8_t TCPSocketHEARTPACK_LinkFlag = 1;
	
	ULONG ulSocketStateApp;
	ULONG ulSocketStatePad;	
	ULONG ulSocketStateDebug;
	NX_PACKET *response_ptr;

	server_ipv4_address_app.nxd_ip_version = NX_IP_VERSION_V4;
	server_ipv4_address_app.nxd_ip_address.v4 = TCP_APP_SERVER_ADDRESS;

	server_ipv4_address_pad.nxd_ip_version = NX_IP_VERSION_V4;
	server_ipv4_address_pad.nxd_ip_address.v4 = TCP_PAD_SERVER_ADDRESS;
	
	server_ipv4_address_debug.nxd_ip_version = NX_IP_VERSION_V4;
	server_ipv4_address_debug.nxd_ip_address.v4 = TCP_DEBUG_SERVER_ADDRESS;

	while(1)
	{
		tx_thread_sleep(500);

		if(g_ucDM9162LinkStatus != 2)
			continue;

#if 1/* TCPSocketApp */
		if(ucSocketAppNeedConnect == _false_)
		{
			ret_netx = nx_icmp_ping(&ip_0, TCP_APP_SERVER_ADDRESS, NULL, 0, &response_ptr, 1000); /* NX_WAIT_FOREVER */
			if(ret_netx == NX_SUCCESS)
			{
				ucEthPingAppError = 0;
				if(g_tPrintfFlg.bEthPing == _true_)
					log_trace("%s --> Ping 192.168.2.220 Ok.", __func__);

				if(g_tPrintfFlg.bEthGateway == _true_)
				{
					/* 获取当前配置的默认网关 */
					ULONG ip_gateway_address;
					ret_netx = nx_ip_gateway_address_get(&ip_0, &ip_gateway_address);
					log_trace("%s --> nx_ip_gateway_address_get() ret_netx = 0x%.2X, ip_gateway_address = 0x%X.", __func__, ret_netx, ip_gateway_address);
				}
			}
			else
			{
				log_error("%s --> Ping 192.168.2.220 Error(0x%.2X).", __func__, ret_netx);
				ucEthPingAppError++;
				if(ucEthPingAppError >= 2)
				{
					ucEthPingAppError = 0;
					ucSocketAppNeedConnect = _true_;
					nx_tcp_socket_disconnect(&gd_TCPSocketApp, 200);
				}
			}
			nx_packet_release(response_ptr);
		}
		else if(ucSocketAppNeedConnect == _true_)
		{
			/* 获取socket状态 */
			ret_netx = nx_tcp_socket_info_get(&gd_TCPSocketApp, NULL, NULL, NULL, NULL, NULL, NULL, NULL, &ulSocketStateApp, NULL, NULL, NULL);
			if(ret_netx == NX_SUCCESS)
			{
//				log_info("%s --> TCPSocketApp Get State Success.Code = %d.", __func__, ulSocketStateXav);
			}
			else
			{
				log_error("%s --> TCPSocketApp Get Info Error(0x%.2X).", __func__, ret_netx);
			}

			if(ulSocketStateApp != NX_TCP_CLOSED)
				nx_tcp_socket_disconnect(&gd_TCPSocketApp, 200);

			if(ulSocketStateApp == NX_TCP_CLOSED)  /* NX_TCP_ESTABLISHED  NX_TCP_CLOSED */
			{
				/* 连接远程服务器 */
				ret_netx = nxd_tcp_client_socket_connect(
				               &gd_TCPSocketApp,         /* TCP SOCKET指针 */
				               &server_ipv4_address_app, /* 远程服务器IP地址 */
				               TCP_APP_SERVER_PORT,      /* 远程服务器端口号 */
				               1000);                    /* 连接远程服务器等待时间 NX_WAIT_FOREVER */
				if(ret_netx == NX_SUCCESS)
				{
					ucSocketAppNeedConnect = _false_;
					log_info("%s --> TCPSocketApp Connect Ok.", __func__);					
				}
				else
				{
					log_error("%s --> TCPSocketApp Connect Error(0x%.2X).", __func__, ret_netx);									
				}
			}
		}
#endif
#if 1/* TCPSocketPad */
		if(ucSocketPadNeedConnect == _false_)
		{
			ret_netx = nx_icmp_ping(&ip_0, TCP_PAD_SERVER_ADDRESS, NULL, 0, &response_ptr, 1000); /* NX_WAIT_FOREVER */
			if(ret_netx == NX_SUCCESS)
			{
				ucEthPingPadError = 0;
				if(g_tPrintfFlg.bEthPing == _true_)
					log_trace("%s --> Ping 192.168.2.220 Ok.", __func__);
			}
			else
			{
				log_error("%s --> Ping 192.168.2.220 Error(0x%.2X).", __func__, ret_netx);
				ucEthPingPadError++;
				if(ucEthPingPadError >= 2)
				{
					ucEthPingPadError = 0;
					ucSocketPadNeedConnect = _true_;
					nx_tcp_socket_disconnect(&gd_TCPSocketPad, 200);
				}
			}
			nx_packet_release(response_ptr);
		}
		else if(ucSocketPadNeedConnect == _true_)
		{
			/* 获取socket状态 */
			ret_netx = nx_tcp_socket_info_get(&gd_TCPSocketPad, NULL, NULL, NULL, NULL, NULL, NULL, NULL, &ulSocketStatePad, NULL, NULL, NULL);
			if(ret_netx == NX_SUCCESS)
			{
//				log_info("%s --> TCPSocketPad Get State Success.Code = %d.", __func__, ulSocketStateXav);
			}
			else
			{
				log_error("%s --> TCPSocketPad Get Info Error(0x%.2X).", __func__, ret_netx);
			}

			if(ulSocketStatePad != NX_TCP_CLOSED)
				nx_tcp_socket_disconnect(&gd_TCPSocketPad, 200);

			if(ulSocketStatePad == NX_TCP_CLOSED)  /* NX_TCP_ESTABLISHED  NX_TCP_CLOSED */
			{
				/* 连接远程服务器 */
				ret_netx = nxd_tcp_client_socket_connect(
				               &gd_TCPSocketPad,         /* TCP SOCKET指针 */
				               &server_ipv4_address_pad, /* 远程服务器IP地址 */
				               TCP_PAD_SERVER_PORT,      /* 远程服务器端口号 */
				               1000);                    /* 连接远程服务器等待时间 NX_WAIT_FOREVER */
				if(ret_netx == NX_SUCCESS)
				{
					ucSocketPadNeedConnect = _false_;
					log_info("%s --> TCPSocketPad Connect Ok.", __func__);				
				}
				else
				{
					log_error("%s --> TCPSocketPad Connect Error(0x%.2X).", __func__, ret_netx);			
				}
			}
		}
#endif		
#if 1 /* TCPSocketDebug */
		if(ucSocketDebugNeedConnect == _false_)
		{
			ret_netx = nx_icmp_ping(&ip_0, TCP_DEBUG_SERVER_ADDRESS, NULL, 0, &response_ptr, 1000); /* NX_WAIT_FOREVER */
			if(ret_netx == NX_SUCCESS)
			{
				ucEthPingDebugError = 0;
				if(g_tPrintfFlg.bEthPing == _true_)
					log_trace("%s --> Ping 192.168.2.220 Ok.", __func__);
			}
			else
			{
				log_error("%s --> Ping 192.168.2.220 Error(0x%.2X).", __func__, ret_netx);
				ucEthPingDebugError++;
				if(ucEthPingDebugError >= 2)
				{
					ucEthPingDebugError = 0;
					ucSocketDebugNeedConnect = _true_;
					nx_tcp_socket_disconnect(&gd_TCPSocketDebug, 200);
				}
			}
			nx_packet_release(response_ptr);
		}
		else if(ucSocketDebugNeedConnect == _true_)
		{
			/* 获取socket状态 */
			ret_netx = nx_tcp_socket_info_get(&gd_TCPSocketDebug, NULL, NULL, NULL, NULL, NULL, NULL, NULL, &ulSocketStateDebug, NULL, NULL, NULL);
			if(ret_netx == NX_SUCCESS)
			{
//				log_info("%s --> TCPSocketDebug Get State Success.Code = %d.", __func__, ulSocketStatePad);
			}
			else
			{
				log_error("%s --> TCPSocketDebug Get Info Error(0x%.2X).", __func__, ret_netx);
			}

			if(ulSocketStateDebug != NX_TCP_CLOSED)
				nx_tcp_socket_disconnect(&gd_TCPSocketDebug, 200);

			if(ulSocketStateDebug == NX_TCP_CLOSED)  /* NX_TCP_ESTABLISHED  NX_TCP_CLOSED */
			{
				/* 连接远程服务器 */
				ret_netx = nxd_tcp_client_socket_connect(
				               &gd_TCPSocketDebug,         /* TCP SOCKET指针 */
				               &server_ipv4_address_debug, /* 远程服务器IP地址 */
				               TCP_DEBUG_SERVER_PORT,      /* 远程服务器端口号 */
				               1000);                      /* 连接远程服务器等待时间 NX_WAIT_FOREVER */
				if(ret_netx == NX_SUCCESS)
				{
					ucSocketDebugNeedConnect = _false_;
					log_info("%s --> TCPSocketDebug Connect Ok.", __func__);					
				}
				else
				{
					log_error("%s --> TCPSocketDebug Connect Error(0x%.2X).", __func__, ret_netx);				
				}
			}
		}
#endif
	}
}
	
/*
*********************************************************************************************************
*   函 数 名: AppTaskUartRecv
*   功能说明: 串口数据接收与处理
*   形    参: thread_input 是在创建该任务时传递的形参
*   返 回 值: 无
    优 先 级: 7
*********************************************************************************************************
*/
static void AppTaskUartRecv(ULONG thread_input)
{
	log_info("into %s.", __func__);

	UINT ret_tx;
	int8_t ret_gd = 0;
	uint16_t n = 0;	
	pUartData_T ptUartData;

	while(1)
	{
		ret_tx = tx_queue_receive(&QueueUartRecv, &ptUartData, TX_WAIT_FOREVER);
		if(ret_tx == TX_SUCCESS)
		{
#if 0
			printf("\r\n[AppTaskUartRecv] receive len = %d\r\n", ptUartData->usBytes);
			for(uint8_t i = 0; i < ptUartData->usBytes; i++)
				printf("%.2X ", ptUartData->ucaData[i]);
#endif
			if(ptUartData->ucCom == 0x01)  /*  */
			{
#if USE_UART1_DEBUG
				if(g_tPrintfFlg.bUart1)
				{
					log_trace("%s --> Uart1 Recv Data Bytes = %d", __func__, ptUartData->usBytes);
					printf("%s", ptUartData->ucaData);
					for(uint16_t i = 0; i < ptUartData->usBytes; i++)
						printf("%.2X ", ptUartData->ucaData[i]);
					printf("\r\n");
				}
#endif
				gd_ParseUartDebug(ptUartData->ucaData, ptUartData->usBytes);
			}	
//			TX_MEMSET((void *)ptUartData->ucaData, '\0', 512);
		} /* if (ret_tx == TX_SUCCESS) */
		else if(ret_tx != 0x0A)
		{
			log_error("%s --> Queue_UsartReceive Receive Error(0x%.2X).", __func__, ret_tx);
		}
	}
}

/*
****************************************************************************
* 函 数 名： gd_ParseEthReceiveData
* 功能说明： 解析以太网接收的数据
* 形    参： _Data: 待解析数据
*            _Bytes: 待解析数据总长度
* 返 回 值： 无
****************************************************************************
*/
static int8_t gd_ParseEthRecvData(uint8_t *_ucData, uint32_t _ulBytes)
{
	__IO uint32_t ulBytes = 0;

	ulBytes = _ulBytes;

	if(g_tPrintfFlg.bEthRecv == _true_)
	{
		log_debug("%s --> Eth Receive Data Bytes = %d", __func__, ulBytes);
		for(uint8_t ucI = 0; ucI < ulBytes; ucI++)
			printf("%.2X ", _ucData[ucI]);
		printf("\r\n");
	}
	
	return 0;
}

/*
*********************************************************************************************************
*   函 数 名: gd_ParseUartDebug
*   功能说明: 解析调试串口接收的数据并执行相应功能
*   形    参: _ucData: 接收到的数据
*             _ulBytes: 接收到的数据长度
*   返 回 值: -1：失败
*              0：成功
*********************************************************************************************************
*/
static int8_t gd_ParseUartDebug(uint8_t *_ucData, uint32_t _ulBytes)
{
	uint32_t ulBytes = 0;
	UINT status = 0;
	
	ulBytes = _ulBytes;

	/* 串口 */
	if(_ucData[0] == 'U' && _ucData[1] == '1' && ulBytes == 2)
		g_tPrintfFlg.bUart1 = ~g_tPrintfFlg.bUart1;
	else if(_ucData[0] == 'U' && _ucData[1] == '2' && ulBytes == 2)
		g_tPrintfFlg.bUart2 = ~g_tPrintfFlg.bUart2;
	else if(_ucData[0] == 'U' && _ucData[1] == '3' && ulBytes == 2)
		g_tPrintfFlg.bUart3 = ~g_tPrintfFlg.bUart3;
	else if(_ucData[0] == 'U' && _ucData[1] == '4' && ulBytes == 2)
		g_tPrintfFlg.bUart4 = ~g_tPrintfFlg.bUart4;
	else if(_ucData[0] == 'U' && _ucData[1] == '5' && ulBytes == 2)
		g_tPrintfFlg.bUart5 = ~g_tPrintfFlg.bUart5;
	else if(_ucData[0] == 'U' && _ucData[1] == '6' && ulBytes == 2)
		g_tPrintfFlg.bUart6 = ~g_tPrintfFlg.bUart6;
	else if(_ucData[0] == 'U' && _ucData[1] == '7' && ulBytes == 2)
		g_tPrintfFlg.bUart7 = ~g_tPrintfFlg.bUart7;
	else if(_ucData[0] == 'U' && _ucData[1] == '8' && ulBytes == 2)
		g_tPrintfFlg.bUart8 = ~g_tPrintfFlg.bUart8;
	/* 以太网 */
	else if(_ucData[0] == 'E' && _ucData[1] == '1' && ulBytes == 2)
		g_tPrintfFlg.bEthPing = ~g_tPrintfFlg.bEthPing;
	else if(_ucData[0] == 'E' && _ucData[1] == '2' && ulBytes == 2)
		g_tPrintfFlg.bEthGateway = ~g_tPrintfFlg.bEthGateway;
	else if(_ucData[0] == 'E' && _ucData[1] == '3' && ulBytes == 2)
		g_tPrintfFlg.bEthPhyLink = ~g_tPrintfFlg.bEthPhyLink;
	else if(_ucData[0] == 'E' && _ucData[1] == '4' && ulBytes == 2)
		g_tPrintfFlg.bEthRecv = ~g_tPrintfFlg.bEthRecv;
	/* 通信外设 */
	else if(_ucData[0] == 'C' && _ucData[1] == '1' && ulBytes == 2)
		g_tPrintfFlg.bCan1 = ~g_tPrintfFlg.bCan1;
	else if(_ucData[0] == 'C' && _ucData[1] == '2' && ulBytes == 2)
		g_tPrintfFlg.bCan2 = ~g_tPrintfFlg.bCan2;
	/* 系统应用 */
	else if(_ucData[0] == 'P' && _ucData[1] == '1' && ulBytes == 2)
		g_tPrintfFlg.bSystemTime = ~g_tPrintfFlg.bSystemTime;
	else if(_ucData[0] == 'P' && _ucData[1] == '2' && ulBytes == 2)
		g_tPrintfFlg.bIwdgFeed = ~g_tPrintfFlg.bIwdgFeed;
	else if(_ucData[0] == 'P' && _ucData[1] == '3' && ulBytes == 2)
		g_tPrintfFlg.bDi = ~g_tPrintfFlg.bDi;
	else if(_ucData[0] == 'P' && _ucData[1] == '4' && ulBytes == 2)
		g_tPrintfFlg.bTemp = ~g_tPrintfFlg.bTemp;	
	else if(_ucData[0] == 'P' && _ucData[1] == '5' && ulBytes == 2)
		g_tPrintfFlg.bAdc = ~g_tPrintfFlg.bAdc;	
	else if(_ucData[0] == 'P' && _ucData[1] == '6' && ulBytes == 2)
		g_tPrintfFlg.bPad = ~g_tPrintfFlg.bPad;	
	else if(_ucData[0] == 'P' && _ucData[1] == '7' && ulBytes == 2)
		g_tPrintfFlg.bGpu = ~g_tPrintfFlg.bGpu;	
	
	/* 配置RTC时钟信息，@T240731-3-121212，表示24年7月31日 星期3 12时12分12秒 */
	else if(_ucData[0] == '@' && _ucData[1] == 'T')
	{
		uint8_t ucaYear[5];
		uint8_t ucaMonth[5];
		uint8_t ucaDay[5];
		uint8_t ucaWeek[5];
		uint8_t ucaHour[5];
		uint8_t ucaMinute[5];
		uint8_t ucaSecond[5];

		memcpy(ucaYear,   &_ucData[2], 2);
		memcpy(ucaMonth,  &_ucData[4], 2);
		memcpy(ucaDay,    &_ucData[6], 2);
		memcpy(ucaWeek,   &_ucData[9], 1);
		memcpy(ucaHour,   &_ucData[11], 2);
		memcpy(ucaMinute, &_ucData[13], 2);
		memcpy(ucaSecond, &_ucData[15], 2);

		timeType_T t_timeType;

		t_timeType.ucYear   = atoi((char*)ucaYear);
		t_timeType.ucMonth  = atoi((char*)ucaMonth);
		t_timeType.ucDay    = atoi((char*)ucaDay);
		t_timeType.ucWeek   = atoi((char*)ucaWeek);;
		t_timeType.ucHour   = atoi((char*)ucaHour);;
		t_timeType.ucMinute = atoi((char*)ucaMinute);;
		t_timeType.ucSecond = atoi((char*)ucaSecond);;

//		log_info("%d-%d-%d(%d)  %d:%d:%d", t_timeType.ucYear, t_timeType.ucMonth, t_timeType.ucDay, t_timeType.ucWeek,
//		             t_timeType.ucHour, t_timeType.ucMinute, t_timeType.ucSecond);

		DS3231_SetTime(t_timeType);
	}
	
	else if(_ucData[0] == '1')
	{
		bsp_SetTIMforInt(TIM6, 50, 0, 0);
	}
	else if(_ucData[0] == '2')
	{
		bsp_SetTIMforInt(TIM6, 0, 0, 0);	
		
		log_info("%s --> %lld", __func__, sendnum0);
		sendnum0 = 0;
	}
	
	else if(_ucData[0] == '*')
		DispTaskInfo();
	else if(_ucData[0] == '#')
		TX_MEMSET(&g_tPrintfFlg, 0, sizeof(PrintfFlg_T));
	else if(_ucData[0] == '$')
	{
		log_info("%s --> NVIC_SystemReset()", __func__);	
		NVIC_SystemReset();	
	}
	
	return 0;
}

/* TIM定时中断服务程序范例，必须清中断标志 */
void TIM6_DAC_IRQHandler(void)
{
	if((TIM6->SR & TIM_FLAG_UPDATE) != RESET)
	{
		TIM6->SR = ~ TIM_FLAG_UPDATE;
		
		// 添加用户代码
		tx_semaphore_put(&SemIsSend);	
	}
}

/*
*********************************************************************************************************
*	函 数 名: AppTaskCreate
*	功能说明: 创建应用任务
*	形    参: 无
*	返 回 值: 无
*********************************************************************************************************
*/
static void AppTaskCreate(void)
{
	uint8_t ret_tx;

	printf("\r\n");
	printf("/*****************************************************************************************************/\r\n");
	printf("\r\n");
	printf("                                             Create Task\r\n");
	printf("\r\n");
	printf("/*****************************************************************************************************/\r\n");

	ret_tx = tx_thread_create(&AppTaskEthTCB,            /* 任务控制块地址 */
							  "App Eth",                 /* 任务名 */
							  AppTaskEth,                /* 启动任务函数地址 */
							  0,                         /* 传递给任务的参数 */
							  &AppTaskEthStk[0],         /* 堆栈基地址 */
							  APP_CFG_TASK_ETH_STK_SIZE, /* 堆栈空间大小 */
							  APP_CFG_TASK_ETH_PRIO,     /* 任务优先级*/
							  APP_CFG_TASK_ETH_PRIO,     /* 任务抢占阀值 */
							  TX_NO_TIME_SLICE,          /* 不开启时间片 */
							  TX_AUTO_START);            /* 创建后立即启动 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> AppTaskEth() Task Create Ok.", __func__);
	else
		log_error("%s --> AppTaskEth() Task Create Error(0x%.2X).", __func__, ret_tx);

	ret_tx = tx_thread_create(&AppTaskEthRecvTCB,             /* 任务控制块地址 */
							  "App EthRecv",                  /* 任务名 */
							  AppTaskEthRecv,                 /* 启动任务函数地址 */
							  0,                              /* 传递给任务的参数 */
							  &AppTaskEthRecvStk[0],          /* 堆栈基地址 */
							  APP_CFG_TASK_ETH_RECV_STK_SIZE, /* 堆栈空间大小 */
							  APP_CFG_TASK_ETH_RECV_PRIO,     /* 任务优先级*/
							  APP_CFG_TASK_ETH_RECV_PRIO,     /* 任务抢占阀值 */
							  TX_NO_TIME_SLICE,               /* 不开启时间片 */
							  TX_DONT_START);                 /* 创建后立即启动 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> AppTaskEthRecv() Task Create Ok.", __func__);
	else
		log_error("%s --> AppTaskEthRecv() Task Create Error(0x%.2X).", __func__, ret_tx);

	tx_thread_terminate(&AppTaskEthRecvTCB);


	ret_tx = tx_thread_create(&AppTaskPhyCheckTCB,             /* 任务控制块地址 */
							  "App PhyCheck",                  /* 任务名 */
							  AppTaskPhyCheck,                 /* 启动任务函数地址 */
							  0,                               /* 传递给任务的参数 */
							  &AppTaskPhyCheckStk[0],          /* 堆栈基地址 */
							  APP_CFG_TASK_PHY_CHECK_STK_SIZE, /* 堆栈空间大小 */
							  APP_CFG_TASK_PHY_CHECK_PRIO,     /* 任务优先级*/
							  APP_CFG_TASK_PHY_CHECK_PRIO,     /* 任务抢占阀值 */
							  TX_NO_TIME_SLICE,                /* 不开启时间片 */
							  TX_DONT_START);                  /* 创建后立即启动 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> AppTaskPhyCheck() Task Create Ok.", __func__);
	else
		log_error("%s --> AppTaskPhyCheck() Task Create Error(0x%.2X).", __func__, ret_tx);

	tx_thread_terminate(&AppTaskPhyCheckTCB);

	ret_tx = tx_thread_create(&AppTaskEthLinkTCB,             /* 任务控制块地址 */
							  "App EthLink",                  /* 任务名 */
							  AppTaskEthLink,                 /* 启动任务函数地址 */
							  0,                              /* 传递给任务的参数 */
							  &AppTaskEthLinkStk[0],          /* 堆栈基地址 */
							  APP_CFG_TASK_ETH_LINK_STK_SIZE, /* 堆栈空间大小 */
							  APP_CFG_TASK_ETH_LINK_PRIO,     /* 任务优先级*/
							  APP_CFG_TASK_ETH_LINK_PRIO,     /* 任务抢占阀值 */
							  TX_NO_TIME_SLICE,               /* 不开启时间片 */
							  TX_DONT_START);                 /* 创建后立即启动 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> AppTaskEthLink() Task Create Ok.", __func__);
	else
		log_error("%s --> AppTaskEthLink() Task Create Error(0x%.2X).", __func__, ret_tx);

	tx_thread_terminate(&AppTaskEthLinkTCB);
	
	ret_tx = tx_thread_create(&AppTaskUartRecvTCB,             /* 任务控制块地址 */
	                          "App UartRecv",                  /* 任务名 */
	                          AppTaskUartRecv,                 /* 启动任务函数地址 */
	                          0,                               /* 传递给任务的参数 */
	                          &AppTaskUartRecvStk[0],          /* 堆栈基地址 */
	                          APP_CFG_TASK_UART_RECV_STK_SIZE, /* 堆栈空间大小 */
	                          APP_CFG_TASK_UART_RECV_PRIO,     /* 任务优先级*/
	                          APP_CFG_TASK_UART_RECV_PRIO,     /* 任务抢占阀值 */
	                          TX_NO_TIME_SLICE,                /* 不开启时间片 */
	                          TX_AUTO_START);                  /* 创建后立即启动 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> AppTaskUartRecv() Task Create Ok.", __func__);
	else
		log_error("%s --> AppTaskUartRecv() Task Create Error(0x%.2X).", __func__, ret_tx);
			
	printf("\r\n");
	printf("/*****************************************************************************************************/\r\n");
	printf("                                             Create Over\r\n");
	printf("/*****************************************************************************************************/\r\n");
}

/*
*********************************************************************************************************
*	函 数 名: AppObjCreate
*	功能说明: 创建任务通讯
*	形    参: 无
*	返 回 值: 无
*********************************************************************************************************
*/
static void AppObjCreate(void)
{
	uint8_t ret_tx;

	printf("\r\n");
	printf("/*****************************************************************************************************/\r\n");
	printf("\r\n");
	printf("                                             Create Obj\r\n");
	printf("\r\n");
	printf("/*****************************************************************************************************/\r\n");

	/* 创建互斥信号量 */
	tx_mutex_create(&AppPrintfSemp, "AppPrintfSemp", TX_NO_INHERIT);
	
	/* 创建计数信号量 */
	ret_tx = tx_semaphore_create(&SemIsSend, "SemIsSend", 0);
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> SemIsSend Create Ok.", __func__);
	else
		log_error("%s --> SemIsSend Create Error(0x%.2X).", __func__, ret_tx);
	
	/* 创建看门狗事件标志组 */
	ret_tx = tx_event_flags_create(&EventGroupIwdg, "EventGroupIwdg");
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> EventGroupIwdg Create Ok.", __func__);
	else
		log_error("%s --> EventGroupIwdg Create Error(0x%.2X).", __func__, ret_tx);
	
	/* 传值 */
	ret_tx = tx_queue_create(&QueueEthRecv,
							 "QueueEthRecv",
							 QueueEthRecvMessageSize, /* 每次消息队列发送的数据大小，单位32bit，范围1-16，最大64字节 */
							 (VOID *)QueueEthRecvBuf,
							 QueueEthRecvQueueSize);  /* 单位字节，表示可用于消息队列的总字节数，必须是4字节的倍数 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> QueueEthRecv Create Ok.", __func__);
	else
		log_error("%s --> QueueEthRecv Create Error(0x%.2X).", __func__, ret_tx);

	/* 传指 */
	ret_tx = tx_queue_create(&QueueUartRecv,
	                         "QueueUartRecv",
	                         QueueUartRecvMessageSize, /* 每次消息队列发送的数据大小，单位32bit，范围1-16，最大64字节 */
	                         (VOID *)QueueUartRecvBuf,
	                         QueueUartRecvQueueSize);  /* 单位字节，表示可用于消息队列的总字节数，必须是4字节的倍数 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> QueueUartRecv Create Ok.", __func__);
	else
		log_error("%s --> QueueUartRecv Create Error(0x%.2X).", __func__, ret_tx);
}

/*
*********************************************************************************************************
*	函 数 名: App_Printf
*	功能说明: 线程安全的printf方式
*	形    参: 同printf的参数。
*             在C中，当无法列出传递函数的所有实参的类型和数目时,可以用省略号指定参数表
*	返 回 值: 无
*********************************************************************************************************
*/
static void App_Printf(const char *fmt, ...)
{
	char  buf_str[1000 + 1]; /* 特别注意，如果printf的变量较多，注意此局部变量的大小是否够用 */
	va_list   v_args;


	va_start(v_args, fmt);
	(void)vsnprintf((char       *)&buf_str[0],
	                (size_t) sizeof(buf_str),
	                (char const *) fmt,
	                v_args);
	va_end(v_args);

	/* 互斥操作 */
	tx_mutex_get(&AppPrintfSemp, TX_WAIT_FOREVER);

	printf("%s", buf_str);

	tx_mutex_put(&AppPrintfSemp);
}

/*
*********************************************************************************************************
*	函 数 名: DispTaskInfo
*	功能说明: 将ThreadX任务信息通过串口打印出来
*	形    参：无
*	返 回 值: 无
*********************************************************************************************************
*/
static void DispTaskInfo(void)
{
	TX_THREAD *p_tcb;           /* 定义一个任务控制块指针 */

	p_tcb = &AppTaskStartTCB;

	/* 打印标题 */
	App_Printf("================================================================\r\n");
#if USE_RTC == 0
	App_Printf("自然时间     : 20%02d/%02d/%02d(Week%d) —%02d:%02d:%02d—%.1f℃\r\n", g_tTimeType.ucYear, g_tTimeType.ucMonth, g_tTimeType.ucDay, g_tTimeType.ucWeek,
	           g_tTimeType.ucHour, g_tTimeType.ucMinute, g_tTimeType.ucSecond, g_tTimeType.fTemp);
#endif
	App_Printf("版本日期     : %s %s\r\n", __DATE__, __TIME__);
	App_Printf("工程版本     : %s\r\n", __ECONTROLLER_APP_VERSION);  	
	App_Printf("CPU利用率    : %.2f%%\r\n", OSCPUUsage);  
	App_Printf("任务执行时间 : %.9fs\r\n", (double)_tx_execution_thread_time_total / SystemCoreClock);
	App_Printf("空闲执行时间 : %.9fs\r\n", (double)_tx_execution_idle_time_total / SystemCoreClock);
	App_Printf("中断执行时间 : %.9fs\r\n", (double)_tx_execution_isr_time_total / SystemCoreClock);
	App_Printf("系统执行时间 : %.9fs\r\n", (double)(_tx_execution_thread_time_total + \
	           _tx_execution_idle_time_total +  \
	           _tx_execution_isr_time_total) / SystemCoreClock);
	App_Printf("系统执行时间 : %.3fh\r\n", ((double)(_tx_execution_thread_time_total + \
	                                        _tx_execution_idle_time_total +  \
	                                        _tx_execution_isr_time_total) / SystemCoreClock) / 3600);
	App_Printf("===============================================================\r\n");
	App_Printf(" 任务优先级 任务栈大小 当前使用栈  最大栈使用   任务名\r\n");
	App_Printf("   Prio     StackSize   CurStack    MaxStack   Taskname\r\n");

	/* 遍历任务控制列表TCB list)，打印所有的任务的优先级和名称 */
	while(p_tcb != (TX_THREAD *)0)
	{

		App_Printf("   %2d        %5d      %5d       %5d      %s\r\n",
		           p_tcb->tx_thread_priority,
		           p_tcb->tx_thread_stack_size,
		           (int)p_tcb->tx_thread_stack_end - (int)p_tcb->tx_thread_stack_ptr,
		           (int)p_tcb->tx_thread_stack_end - (int)p_tcb->tx_thread_stack_highest_ptr,
		           p_tcb->tx_thread_name);


		p_tcb = p_tcb->tx_thread_created_next;

		if(p_tcb == &AppTaskStartTCB) break;
	}
}

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
