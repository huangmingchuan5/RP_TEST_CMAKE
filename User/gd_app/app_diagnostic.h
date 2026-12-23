#ifndef __APP_ECONTROLLER_H
#define __APP_ECONTROLLER_H

#include "stm32h7xx_hal.h"

/*****************************************************************************

                                  配置宏定义

******************************************************************************/
#define _true_                       1
#define _false_                      0

#define USE_UART1_DEBUG              1
#define USE_UART2_DEBUG              0
#define USE_UART3_DEBUG              0
#define USE_UART4_DEBUG              0
#define USE_UART5_DEBUG              0
#define USE_UART6_DEBUG              0
#define USE_UART7_DEBUG              0
#define USE_UART8_DEBUG              0

#define USE_CAN1_DEBUG               0
#define USE_CAN2_DEBUG               0

#define USE_RTC                      1

#define USE_AD76061_DEBUG            0
#define USE_AD76062_DEBUG            0

#define BIT_3	                     (0 << 3)
#define BIT_4	                     (0 << 4)
#define BIT_5	                     (0 << 5)
#define BIT_6	                     (0 << 6)
#define BIT_7	                     (1 << 7)
#define BIT_8	                     (1 << 8)
#define BIT_9	                     (1 << 9)
#define BIT_10	                     (0 << 10)
#define BIT_12	                     (0 << 12)
#define BIT_13	                     (0 << 13)
#define BIT_ALL                      (BIT_3 | BIT_4 | BIT_5 | BIT_6 | BIT_7 | BIT_8 | BIT_9 | BIT_10 | BIT_12 | BIT_13)


/* 事件组标志定义 */ 
#define EVENTBIT_0  (1 << 0)
#define EVENTBIT_1  (1 << 1)
#define EVENTBIT_2  (1 << 2)
#define EVENTBIT_3  (1 << 3)
#define EVENTBIT_4  (1 << 4)
#define EVENTBIT_5  (1 << 5)
#define EVENTBIT_6  (1 << 6)
#define EVENTBIT_7  (1 << 7)
#define EVENTBIT_8  (1 << 8)
#define EVENTBIT_9  (1 << 9)
#define EVENTBIT_10 (1 << 10)
#define EVENTBIT_11 (1 << 11)
#define EVENTBIT_12 (1 << 12)
#define EVENTBIT_ALL  (EVENTBIT_0 | EVENTBIT_1 | EVENTBIT_2 | EVENTBIT_3 | EVENTBIT_4 | EVENTBIT_5 | EVENTBIT_6 | \
EVENTBIT_7 | EVENTBIT_8 | EVENTBIT_9 | EVENTBIT_10 | EVENTBIT_11 | EVENTBIT_12)


/*****************************************************************************

                                    定义结构体类型

******************************************************************************/
/* Printf flag 结构体数据 */
#pragma pack(1)
typedef struct tagPrintfFlg_T
{
	/* 串口外设 */
	__IO uint8_t bUart1: 1; /* 串口1接收打印 */
	__IO uint8_t bUart2: 1; /* 串口2接收打印 */
	__IO uint8_t bUart3: 1; /* 串口3接收打印 */
	__IO uint8_t bUart4: 1; /* 串口4接收打印 */
	__IO uint8_t bUart5: 1; /* 串口5接收打印 */
	__IO uint8_t bUart6: 1; /* 串口6接收打印 */
	__IO uint8_t bUart7: 1; /* 串口7接收打印 */
	__IO uint8_t bUart8: 1; /* 串口8接收打印 */
	/* 以太网信息 */
	__IO uint8_t bEthPing: 1;     /* 以太网ping服务器结果打印 */
	__IO uint8_t bEthGateway: 1;  /* 以太网当前默认网关地址打印 */
	__IO uint8_t bEthPhyLink: 1;  /* 以太网网线插入状态打印 */
	__IO uint8_t bEthRecv: 1;     /* 以太网接收数据打印 */
	__IO uint8_t bEthReserve5: 1; /* 保留 */
	__IO uint8_t bEthReserve6: 1; /* 保留 */
	__IO uint8_t bEthReserve7: 1; /* 保留 */
	__IO uint8_t bEthReserve8: 1; /* 保留 */
	/* 通信外设 */
	__IO uint8_t bCan1: 1;        /* CAN1接收打印 */
	__IO uint8_t bCan2: 1;        /* CAN2接收打印 */
	__IO uint8_t bComReserve3: 1; /* 保留 */
	__IO uint8_t bComReserve4: 1; /* 保留 */
	__IO uint8_t bComReserve5: 1; /* 保留 */
	__IO uint8_t bComReserve6: 1; /* 保留 */
	__IO uint8_t bComReserve7: 1; /* 保留 */
	__IO uint8_t bComReserve8: 1; /* 保留 */
	/* 系统应用 */
	__IO uint8_t bSystemTime: 1;  /* 系统时间 */
	__IO uint8_t bIwdgFeed: 1;    /* 软件看门狗喂狗数据打印 */
	__IO uint8_t bDi: 1;          /* 数字输入状态打印 */
	__IO uint8_t bTemp: 1;        /* 温度打印 */
	__IO uint8_t bAdc: 1;         /* ADC打印 */
	__IO uint8_t bPad: 1;         /* Pad信息打印 */
	__IO uint8_t bGpu: 1;         /* Gpu信息打印 */
	__IO uint8_t bSysReserve8: 1; /* 保留 */	
} PrintfFlg_T, *pPrintfFlg_T;
extern PrintfFlg_T g_tPrintfFlg;
#pragma pack()

/* CAN接收 */
#pragma pack(1)
typedef struct tagCanData_T
{
	__IO uint8_t  ucCom;	
	__IO uint32_t ulIdentifier;
	__IO uint8_t  ucaCanRecvData[8];
} CanData_T, *pCanData_T;
#pragma pack()

/* UART接收 */
#pragma pack(1)
typedef struct tagUartData_T
{
	uint8_t ucCom;
	uint16_t usBytes;
	uint8_t ucaData[1024];
} UartData_T, *pUartData_T;
#pragma pack()

/* 协议包头 */
#pragma pack(1)
typedef struct tagHead_T
{
	__IO uint8_t ucHeadH; /* 包头高位 0x47 */
	__IO uint8_t ucHeadL; /* 包头高位 0x44 */
	__IO uint8_t ucBytes; /* 有效字节长度，不包括 Head和Bytes */
	__IO uint8_t ucNumbs; /* 包计数，每发送一次自增1，0至255循环 */
	__IO uint8_t ucType;  /* 包类型 */
} Head_T, *pHead_T;
#pragma pack()

/* 协议包尾 */
#pragma pack(1)
typedef struct tagTail_T
{
	__IO uint8_t ucCrcH; /* 包尾高位，CRC16校验高位 */
	__IO uint8_t ucCrcL; /* 包尾高位，CRC16校验低位 */
} Tail_T, *pTail_T;
#pragma pack()

/* 按照协议，需要推送至GPU的实时信息 */
#pragma pack(1)
typedef struct tagMessageToGpu_T
{
	Head_T tHead;
	
 	__IO uint16_t usCutDist;      /* 断带油缸位移值 */  
 	__IO uint16_t usPush1Dist;    /* 压实油缸1位移值 */  
 	__IO uint16_t usPush2Dist;    /* 压实油缸2位移值 */  	
 	__IO uint16_t usRoll1Dist;    /* 卷带油缸1位移值 */  		
 	__IO uint16_t usRoll2Dist;    /* 卷带油缸2位移值 */  

	__IO uint16_t usUpConveyRpm;  /* 上输带马达编码器转速 */
	__IO uint32_t ulUpConveyPos;  /* 上输带马达编码器位置 */
	__IO uint16_t usDnConveyRpm;  /* 下输带马达编码器转速 */
	__IO uint32_t ulDnConveyPos;  /* 下输带马达编码器位置 */
	__IO uint16_t usRollRpm;      /* 卷带马达编码器转速 */
	__IO uint32_t ulRollPos;      /* 卷带马达编码器位置 */
	__IO uint16_t usAuxiliaryRpm; /* 输送机马达编码器转速 */
	__IO uint32_t ulAuxiliaryPos; /* 输送机马达编码器位置 */

	__IO float fAngleX;            /* 装备机身X轴角度 */
	__IO float fAngleY;            /* 装备机身Y轴角度 */
	
	__IO uint16_t usTotalPress;   /* 液压系统总压力 */
	__IO uint16_t usEnvCh4;       /* 环境甲烷浓度 */
	__IO uint16_t usFluidLevel;   /* 液压油箱液位 */
	__IO uint16_t usCBoxTemp;     /* 控制箱内部温度 */

	__packed struct
	{
		__IO uint8_t bLocal: 1; /* 本地控制模式 */
		__IO uint8_t bPad: 1;   /* 移动端控制模式 */
		__IO uint8_t bGpu: 1;   /* 辅助控制模式 */	
		__IO uint8_t : 5; 	    /* 预留 */
	} tWorkMode;

	__packed struct
	{
		__IO uint8_t bCh1: 1; /* DI通道1 */
		__IO uint8_t bCh2: 1; /* DI通道2 */
		__IO uint8_t bCh3: 1; /* DI通道3 */	
		__IO uint8_t bCh4: 1; /* DI通道4 */			
		__IO uint8_t : 4; 	  /* 预留 */
	} tDiSta;

	__packed struct
	{
		__IO uint8_t bR1: 1; /* 非安继电器通道1 */
		__IO uint8_t bR2: 1; /* 非安继电器通道2 */
		__IO uint8_t bR3: 1; /* 非安继电器通道3 */	
		__IO uint8_t bR4: 1; /* 非安继电器通道4 */		
		__IO uint8_t bR5: 1; /* 非安继电器通道5 */	
		__IO uint8_t bR6: 1; /* 非安继电器通道6 */			
		__IO uint8_t : 2; 	 /* 预留 */
	} tRelayG1Sta;
	
	__packed struct
	{
		__IO uint8_t bR1: 1; /* 本安继电器通道1 */
		__IO uint8_t bR2: 1; /* 本安继电器通道2 */
		__IO uint8_t bR3: 1; /* 本安继电器通道3 */	
		__IO uint8_t bR4: 1; /* 本安继电器通道4 */		
		__IO uint8_t bR5: 1; /* 本安继电器通道5 */	
		__IO uint8_t bR6: 1; /* 本安继电器通道6 */			
		__IO uint8_t : 2; 	 /* 预留 */
	} tRelayG2Sta;

	__packed struct
	{
		__IO uint8_t bStop: 1; /* 软急停 */
		__IO uint8_t : 7; 	   /* 预留 */
	} tOtherSta;
	
	Tail_T tTail;
} MessageToGpu_T, *pMessageToGpu_T;
#pragma pack()

/* 装备参数 */
#pragma pack(1)
typedef struct tagEquipParm_T
{	
	MessageToGpu_T tMessageToGpu;
} EquipParm_T, *pEquipParm_T;
extern EquipParm_T g_tEquipParm;
#pragma pack()

/*****************************************************************************

                                  内部配置函数

******************************************************************************/


/*****************************************************************************

                                  外部调用函数

******************************************************************************/



#endif /* __APP_ECONTROLLER_H */

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
