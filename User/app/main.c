/*
*********************************************************************************************************
*
*	模块名称 : ThreadX
*	文件名称 : mian.c
*	版    本 : V1.10
*	说    明 : 自动化辅助接管机器人
*
*	修改记录 :
*      版本号      日期        作者       说明
*       V0.7    2022-08-27   gongdivip    1. 修改看门狗喂狗方式，改用事件标志组方式实现
*       V1.10   2023-03-29   gongdivip    1. 修改遥控终端控制流程，直接在串口接收任务中完成
*       V1.11   2023-04-10   gongdivip    1. 增加GPU授时协议
*       V1.12   2023-04-19   gongdivip    1. 使用结构体位域方式，重定义tagPrintfFlg_T结构体数据
*       V1.13   2023-04-23   gongdivip    1. 串口调试打印修改为取反方式，实现打印项次独立启停
*										  2. 修改遥控终端通信断开判断逻辑
*       V1.14   2023-05-10   gongdivip    1. 修改以太网网线插拔检测方式，采用PHY芯片外部中断方式
*       V1.15   2023-05-15   gongdivip    1. 修改当以太网线插拔后，以太网协议栈删除、以太网相关任务终止、复位、重置等
*
*   Copyright (C), 2022-2033
*
*********************************************************************************************************
*/
#include "includes.h"

/*
*********************************************************************************************************
*                                 任务优先级，数值越小优先级越高
*********************************************************************************************************
*/
#define APP_CFG_TASK_START_PRIO                          1u

#define APP_CFG_TASK_ETH_ROBOT_PRIO                      3u
#define APP_CFG_TASK_ETH_RECV_PRIO                       4u
#define APP_CFG_TASK_PHY_CHECK_PRIO                      5u
#define APP_CFG_TASK_ETH_LINK_PRIO                       6u

#define APP_CFG_TASK_UART_RECV_PRIO                      7u
#define APP_CFG_TASK_ACTION_CONTROL_PRIO                 8u
#define APP_CFG_TASK_SPACE_ARM_CONTROL_PRIO              9u
#define APP_CFG_TASK_CAN_RECV_PRIO                      10u
#define APP_CFG_TASK_SENSOR_MONITOR_PRIO                12u
#define APP_CFG_TASK_SEND_TO_XAVIER_PRIO                13u

/*
*********************************************************************************************************
*                                    任务栈大小，单位字节
*********************************************************************************************************
*/
#define  APP_CFG_TASK_START_STK_SIZE                    4096u

#define  APP_CFG_TASK_ETH_ROBOT_STK_SIZE                4096u
#define  APP_CFG_TASK_ETH_RECV_STK_SIZE                 4096u
#define  APP_CFG_TASK_PHY_CHECK_STK_SIZE                4096u
#define  APP_CFG_TASK_ETH_LINK_STK_SIZE                 4096u

#define  APP_CFG_TASK_UART_RECV_STK_SIZE                4096u
#define  APP_CFG_TASK_ACTION_CONTROL_STK_SIZE           4096u
#define  APP_CFG_TASK_SPACE_ARM_CONTROL_STK_SIZE        4096u
#define  APP_CFG_TASK_CAN_RECV_STK_SIZE                 4096u
#define  APP_CFG_TASK_SENSOR_MONITOR_STK_SIZE           4096u
#define  APP_CFG_TASK_SEND_TO_XAVIER_STK_SIZE           4096u

/*
*********************************************************************************************************
*                                            任务定义变量
*********************************************************************************************************
*/
static TX_THREAD AppTaskStartTCB;
static uint64_t AppTaskStartStk[APP_CFG_TASK_START_STK_SIZE / 8];

static TX_THREAD AppTaskEthRobotTCB;
static uint64_t AppTaskEthRobotStk[APP_CFG_TASK_ETH_ROBOT_STK_SIZE / 8];

static TX_THREAD AppTaskEthRecvTCB;
static uint64_t AppTaskEthRecvStk[APP_CFG_TASK_ETH_RECV_STK_SIZE / 8];

static TX_THREAD AppTaskPhyCheckTCB;
static uint64_t AppTaskPhyCheckStk[APP_CFG_TASK_PHY_CHECK_STK_SIZE / 8];

static TX_THREAD AppTaskEthLinkTCB;
static uint64_t AppTaskEthLinkStk[APP_CFG_TASK_ETH_LINK_STK_SIZE / 8];

static TX_THREAD AppTaskUartRecvTCB;
static uint64_t AppTaskUartRecvStk[APP_CFG_TASK_UART_RECV_STK_SIZE / 8];

static TX_THREAD AppTaskActionControlTCB;
static uint64_t AppTaskActionControlStk[APP_CFG_TASK_ACTION_CONTROL_STK_SIZE / 8];

static TX_THREAD AppTaskSpaceArmControlTCB;
static uint64_t AppTaskSpaceArmControlStk[APP_CFG_TASK_SPACE_ARM_CONTROL_STK_SIZE / 8];

static TX_THREAD AppTaskCanRecvTCB;
static uint64_t AppTaskCanRecvStk[APP_CFG_TASK_CAN_RECV_STK_SIZE / 8];

static TX_THREAD AppTaskSensorMonitorTCB;
static uint64_t AppTaskSensorMonitorStk[APP_CFG_TASK_SENSOR_MONITOR_STK_SIZE / 8];

static TX_THREAD AppTaskSendToXavierTCB;
static uint64_t AppTaskSendToXavierStk[APP_CFG_TASK_SEND_TO_XAVIER_STK_SIZE / 8];

/*
*******************************************************************************************************
*                                           内核通信机制定义
*******************************************************************************************************
*/
TX_QUEUE Queue_UsartReceive;               /* 串口数据接收队列 */
uint32_t Queue_UsartReceiveBuffer[180];     /* 定义串口数据接收队列缓冲区 */

TX_QUEUE QueueEthReceive;                  /* 以太网数据接收队列 */
uint32_t QueueEthReceiveBuffer[160];       /* 定义以太网数据接收队列缓冲区 */

TX_QUEUE Queue_CanRecv;                    /* CAN数据接收队列 */
uint32_t Queue_CanRecvBuffer[30];          /* 定义CAN数据接收队列缓冲区 */

TX_QUEUE Queue_ADS12561Receive;            /* ADC1模块数据接收队列 */
uint32_t Queue_ADS12561ReceiveBuffer[120]; /* 定义ADC1模块数据接收队列缓冲区 */
TX_QUEUE Queue_ADS12562Receive;            /* ADC2模块数据接收队列 */
uint32_t Queue_ADS12562ReceiveBuffer[120]; /* 定义ADC2模块数据接收队列缓冲区 */
TX_QUEUE Queue_ADS12563Receive;            /* ADC3模块数据接收队列 */
uint32_t Queue_ADS12563ReceiveBuffer[120]; /* 定义ADC3模块数据接收队列缓冲区 */

TX_EVENT_FLAGS_GROUP EventGroup_Iwdg;

TX_SEMAPHORE Semaphore;
TX_SEMAPHORE Sem_AutoFinish;

/*
*********************************************************************************************************
*                                            函数声明
*********************************************************************************************************
*/
static void AppTaskStart(ULONG thread_input);

static void AppTaskEthRobot(ULONG thread_input); /* 以太网应用任务 */
static void AppTaskEthRecv(ULONG thread_input);  /* 以太网数据接收与解析处理任务 */
static void AppTaskPhyCheck(ULONG thread_input); /* 检查网线插入情况 */
static void AppTaskEthLink(ULONG thread_input);  /* 连接远程服务器 */

static void AppTaskUartRecv(ULONG thread_input); /* 串口数据接收与解析处理任务 */
static void AppTaskCanRecv(ULONG thread_input);  /* CAN数据接收与解析处理任务 */

static void AppTaskActionControl(ULONG thread_input);   /* 机器人动作控制任务 */
static void AppTaskSpaceArmControl(ULONG thread_input); /* 遥控空间控制模式时，机械臂动作控制任务 */

static void AppTaskSensorMonitor(ULONG thread_input); /* 传感器数据监测与处理任务 */
static void AppTaskSendToXavier(ULONG thread_input);  /* 自动控制模式时，将传感数据定时发送至算法系统 */

static void AppTaskCreate(void);
static void AppObjCreate(void);

void App_Printf(const char *fmt, ...);
void DispTaskInfo(void);

static int8_t gd_ParseEthReceiveData(uint8_t *_recv_buff, uint32_t _recv_length); /* 以太网数据解析 */
static int8_t gd_Ads1256Calibration(uint8_t _ucCH, int32_t _lNewMillivolt);
static void gd_InitCalibration(void);

/*
*******************************************************************************************************
*                                            变量
*******************************************************************************************************
*/
extern dm9162_Object_t DM9162;
extern TX_THREAD *netx_thread_ptr;

static TX_MUTEX AppPrintfSemp; /* 用于printf互斥 */
__IO double OSCPUUsage;        /* CPU百分比 */

__IO uint8_t g_ucDM9162LinkStatus = 0; /* 以太网连接状态，0和1都表示初始临时状态，2表示连接上，3表示断开 */

/*
   1、将一个扇区的空间预留出来做为参数区，这里是将第3个扇区作为参数区，
      默认情况下不要将第1个扇区做参数区，因为第1个扇区是默认的boot启动地址。
   2、通过这种定义方式告诉编译器，此空间已经被占用，不让编译器再为这个空间编写程序。
*/
const uint8_t para_flash_area[128 * 1024]     __attribute__((at(0x08000000 + 3 * 128 * 1024)));

#define ROBOT230101001       1
#define ROBOT230101003       0
#define ROBOT230101004       0

#if ROBOT230101001
__IO uint16_t g_usAds1256MillivoltDefault_4mA[24]  = {600, 600, 600, 600, 600, 600, 600, 600,
                                                      600, 600, 600, 600, 600, 600, 600, 600,
                                                      600, 600, 600, 600, 600, 600, 600, 600
                                                     };
__IO uint16_t g_usAds1256MillivoltDefault_20mA[24] = {2940, 2940, 2940, 2940, 2940, 2940, 2940, 2940,
                                                      2940, 2940, 2940, 2940, 2940, 2940, 2940, 2940,
                                                      2940, 2940, 2940, 2940, 2940, 2940, 2940, 2940
                                                     };
/* 使用信号发生器校准的数据 */
__IO uint16_t g_usAd7606MillivoltDefault_4mA[8]  = {600, 600, 600, 598, 600, 600, 600, 600}; /* 使用信号发生器校准的数据 */
//__IO uint16_t g_usAd7606MillivoltDefault_20mA[8] = {2946, 2946, 2943, 2936, 2949, 2946, 2949, 2944}; /* 使用信号发生器校准的数据 */
__IO uint16_t g_usAd7606MillivoltDefault_20mA[8] = {3005, 2986, 2976, 2978, 2698, 2946, 2949, 2944};
/* 使用机器人测试校准的数据，注：大臂最小值无法测试，小臂最小值无法测试 */
//__IO uint16_t g_usAd7606MillivoltDefault_4mA[8]  = {700, 700, 739, 705, 830, 600, 600, 600};
//__IO uint16_t g_usAd7606MillivoltDefault_20mA[8] = {3005, 2986, 2976, 2978, 2698, 2946, 2949, 2944};

#endif

#if ROBOT230101003
__IO uint16_t g_usAds1256MillivoltDefault_4mA[24]  = {587, 587, 584, 587, 587, 586, 587, 587,
                                                      587, 587, 587, 587, 586, 586, 588, 584,
                                                      588, 587, 587, 587, 588, 587, 586, 585
                                                     };
__IO uint16_t g_usAds1256MillivoltDefault_20mA[24] = {2931, 2933, 2917, 2933, 2933, 2924, 2930, 2933,
                                                      2932, 2932, 2933, 2932, 2922, 2926, 2933, 2912,
                                                      2932, 2932, 2932, 2934, 2933, 2931, 2924, 2920
                                                     };
__IO uint16_t g_usAd7606MillivoltDefault_4mA[8]  = {588, 587, 588, 587, 588, 588, 588, 588};
__IO uint16_t g_usAd7606MillivoltDefault_20mA[8] = {2935, 2935, 2936, 2932, 2936, 2936, 2939, 2937};
#endif

#if ROBOT230101004
__IO uint16_t g_usAds1256MillivoltDefault_4mA[24]  = {599, 599, 599, 597, 596, 599, 599, 600,
                                                      597, 597, 599, 599, 599, 599, 599, 599,
                                                      599, 599, 596, 599, 597, 599, 599, 599
                                                     };
__IO uint16_t g_usAds1256MillivoltDefault_20mA[24] = {2941, 2940, 2940, 2929, 2924, 2940, 2942, 2943,
                                                      2927, 2931, 2940, 2939, 2938, 2941, 2939, 2939,
                                                      2940, 2938, 2921, 2939, 2930, 2940, 2939, 2937
                                                     };
__IO uint16_t g_usAd7606MillivoltDefault_4mA[8]  = {599, 598, 600, 601, 600, 600, 597, 599};
__IO uint16_t g_usAd7606MillivoltDefault_20mA[8] = {2943, 2931, 2943, 2944, 2943, 2944, 2926, 2940};
#endif


__IO uint8_t g_ucaAdcReturnData[11]    = {0x47, 0x44, 0x08, 0x00, 0xDC, 0x00, 0x00,  0x00, 0x00, 0x00, 0x00};
__IO uint8_t g_ucaAdcSaveReturnData[9] = {0x47, 0x44, 0x06, 0x00, 0xDB, 0x00, 0x00,  0xDB, 0x7B};
__IO uint8_t g_usAdcCalibrationChannelID = 0;
__IO uint8_t g_ucAdcCalibrationValue = 0;
__IO uint8_t g_ucAdcCalibrationCount = 0;
__IO uint16_t g_usAdcCalibrationMillivolt = 0;

__IO STATE_VAR_E g_varAdc7606CalibrationFinish = _FALSE_;

__IO float g_RobotAccX = 0.0;
__IO float g_RobotAccY = 0.0;
__IO float g_RobotAccZ = 0.0;

/* 调试打印选择标志位 */
PrintfFlg_T g_tPrintfFlg = {0};

SystemTime_T g_tSystemTime = {0};
RobotStateVar_T g_tRobotStateVar;
RobotRunParameters_T g_tRobotRunParameters  = {0};
RobotAutoRunParameters_T g_tRobotAutoRunParameters  = {0};
RobotPadRunParameters_T g_tRobotPadRunParameters  = {0};

RobotSensorData_T g_tRobotSensorData = {0};
RobotArmSpeed_T g_tRobotArmSpeed     = {0};

AnalogCalibrationData_T g_tAnalogCalibrationData = {0};
AnalogCoefficientData_T g_tAnalogCoefficientData = {0};
Ads1256Data_T g_tAds12561Data = {0};
Ads1256Data_T g_tAds12562Data = {0};
Ads1256Data_T g_tAds12563Data = {0};
Ad7606Data_T  g_tAd76061Data  = {0};

/*
*********************************************************************************************************
*   函 数 名: main
*   功能说明: 标准c程序入口。
*   形    参: 无
*   返 回 值: 无
*********************************************************************************************************
*/
int main(void)
{
	/* HAL库，MPU，Cache，时钟等系统初始化 */
	System_Init();

	/* 内核开启前关闭HAL的时间基准 */
	HAL_SuspendTick();

	/* 进入ThreadX内核 */
	tx_kernel_enter();

	while(1);
}

/*
*********************************************************************************************************
*   函 数 名: tx_application_define
*   功能说明: ThreadX专用的任务创建，通信组件创建函数
*   形    参: first_unused_memory  未使用的地址空间
*   返 回 值: 无
*********************************************************************************************************
*/
void tx_application_define(void *first_unused_memory)
{
	/*
	   如果实现任务CPU利用率统计的话，此函数仅用于实现启动任务，统计任务和空闲任务，其它任务在函数
	   AppTaskCreate里面创建。
	*/
	/**************创建启动任务*********************/
	tx_thread_create(&AppTaskStartTCB,             /* 任务控制块地址 */
	                 "App Task Start",            /* 任务名 */
	                 AppTaskStart,                /* 启动任务函数地址 */
	                 0,                           /* 传递给任务的参数 */
	                 &AppTaskStartStk[0],         /* 堆栈基地址 */
	                 APP_CFG_TASK_START_STK_SIZE, /* 堆栈空间大小 */
	                 APP_CFG_TASK_START_PRIO,     /* 任务优先级*/
	                 APP_CFG_TASK_START_PRIO,     /* 任务抢占阀值 */
	                 TX_NO_TIME_SLICE,            /* 不开启时间片 */
	                 TX_AUTO_START);              /* 创建后立即启动 */
}

/*
*************************s********************************************************************************
*   函 数 名: AppTaskStart
*   功能说明: 启动任务。
*   形    参: thread_input 是在创建该任务时传递的形参
*   返 回 值: 无
    优 先 级: 2
*********************************************************************************************************
*/
static void AppTaskStart(ULONG thread_input)
{
	NX_PARAMETER_NOT_USED(thread_input);
	UINT ret_tx;
	ULONG actual_events;

	EXECUTION_TIME TolTime, IdleTime, deltaTolTime, deltaIdleTime;

	__IO uint32_t CPU_Sn0, CPU_Sn1, CPU_Sn2;
	__IO uint8_t ucTimeCount = 0;
	__IO uint8_t ucPadCount = 0;
	__IO uint16_t ucPadRecvNumbsOld = 0;
	__IO uint8_t ucCount1 = 0;
	int8_t ret_gd;
	
	/* 内核开启后，恢复HAL里的时间基准 */
	HAL_ResumeTick();
	
	tx_thread_sleep(5000);
	
	gd_usart1_config(921600); /* 调试 */
	
	/* 检测CPU ID */
	{
		CPU_Sn0 = *(__IO uint32_t*)(0x1FF1E800);
		CPU_Sn1 = *(__IO uint32_t*)(0x1FF1E800 + 4);
		CPU_Sn2 = *(__IO uint32_t*)(0x1FF1E800 + 8);
	}

	App_Printf("/*****************************************************************************************************/\r\n");
	App_Printf("                                     Name  : TakeOverRobot-Application\r\n");
	App_Printf("                                     Date  : %s %s\r\n", __DATE__, __TIME__);
	App_Printf("                                     Anthor: gongdivip@126.com\r\n");
	App_Printf("                                     CPU   : STM32H743IIT6 LQFP176 %dMhz\r\n", SystemCoreClock / 1000000);
	App_Printf("                                     UID   : %08X %08X %08X\r\n", CPU_Sn2, CPU_Sn1, CPU_Sn0);
	App_Printf("/*****************************************************************************************************/\r\n");
	
	/* START：全局变量初始化 */
	{
		g_tRobotStateVar.AnalogCalibrationMode = _NONE_;
		g_tRobotStateVar.OBSReceivedOk = _TRUE_;

		g_tRobotSensorData.tHead.ucHeadH = 0x47;
		g_tRobotSensorData.tHead.ucHeadL = 0x44;
		g_tRobotSensorData.tHead.ucBytes = sizeof(g_tRobotSensorData) - 3;
		g_tRobotSensorData.tHead.ucNumbs = 0x00;
		g_tRobotSensorData.tHead.ucType  = 0x01;

		/* 初始化自动控制结构体参数变量 */
		gd_InitRobotAutoRunParameter(&g_tRobotAutoRunParameters);

		/* 放大器控制信号结构体初始化 */
		gd_InitRobotHavCtrlValParameter(&g_tRobotRunParameters.tRobotHavCtrlValue);
		gd_InitRobotHavCtrlValParameter(&g_tRobotPadRunParameters.tRobotHavCtrlValue);

		/* 模拟量校准值初始化 */
		gd_InitCalibration();
	}
	/* END：全局变量初始化 */

	/* 外设初始化 */
	bsp_Init();

//	/* 初始化netX以太网配置 */
//	gd_netx_config();

	/* 创建任务间通信机制 */
	AppObjCreate();

	/* 创建任务 */
	AppTaskCreate();

	/* 计算CPU利用率 */
	IdleTime = _tx_execution_idle_time_total;
	TolTime  = _tx_execution_thread_time_total + _tx_execution_isr_time_total + _tx_execution_idle_time_total;

#if 0
	gd_iwdg_config(IWDG_PRESCALER_64, 3750); /* 看门狗 IWDG 600(1s) 3124(5s) 3750(6s) 超时溢出 */
#else
	gd_iwdg_config(IWDG_PRESCALER_128, 3125); /* 看门狗 IWDG 10s 超时溢出 */
#endif

	while(1)
	{
		/* CPU利用率统计 */
		ucCount1++;
		if(ucCount1 == 2)  /* 200ms定时 */
		{
			ucCount1       = 0;
			deltaIdleTime = _tx_execution_idle_time_total - IdleTime;
			deltaTolTime  = _tx_execution_thread_time_total + _tx_execution_isr_time_total + _tx_execution_idle_time_total - TolTime;
			OSCPUUsage    = (double)deltaIdleTime / deltaTolTime;
			OSCPUUsage    = 100 - OSCPUUsage * 100;
			IdleTime      = _tx_execution_idle_time_total;
			TolTime       = _tx_execution_thread_time_total + _tx_execution_isr_time_total + _tx_execution_idle_time_total;

			/* 反转硬件看门狗 */
			WDT_CONTROL_TOGGLE();
		}

		/* 软件看门狗喂狗 */
		ret_tx = tx_event_flags_get(&EventGroup_Iwdg,
		                            BIT_ALL,
		                            TX_AND_CLEAR,
		                            &actual_events,
		                            TX_NO_WAIT);
		if(ret_tx == TX_SUCCESS)
		{
			if(actual_events == BIT_ALL)
			{
				gd_iwdg_feed();
			}
		}

		/* 时钟 */
		ucTimeCount++;
		if(ucTimeCount == 10)
		{
			ucTimeCount = 0;
			g_tSystemTime.ucSec++;
			if(g_tSystemTime.ucSec == 60)
			{
				g_tSystemTime.ucSec = 0;
				g_tSystemTime.ucMin++;
				if(g_tSystemTime.ucMin == 60)
				{
					g_tSystemTime.ucMin = 0;
					g_tSystemTime.ucHour++;
				}
			}

			if(g_tPrintfFlg.bSystemTime == _true_)
				log_trace("%s --> 20%02d-%02d-%02d %02d:%02d:%02d", __func__, g_tSystemTime.ucYear, g_tSystemTime.ucMonth, g_tSystemTime.ucDay, g_tSystemTime.ucHour, g_tSystemTime.ucMin, g_tSystemTime.ucSec);
		}

		/* Pad控制 */
		ucPadCount++;
		if(ucPadCount == 3) /* 300ms 进入一次 */
		{
			ucPadCount = 0;
			if(g_tRobotPadRunParameters.ucRecvNumbs != 0)
			{
				if(ucPadRecvNumbsOld == g_tRobotPadRunParameters.ucRecvNumbs)
				{
					ucPadRecvNumbsOld = 0;
					g_tRobotPadRunParameters.ucRecvNumbs = 0;

					gd_InitRobotHavCtrlValParameter(&g_tRobotPadRunParameters.tRobotHavCtrlValue);
					gd_HarveyCtrlBigForeTescBucketPt(&g_tRobotPadRunParameters.tRobotHavCtrlValue);
					gd_HarveyCtrlOffsetGripperROpenCloseBaseRPt(&g_tRobotPadRunParameters.tRobotHavCtrlValue);
					gd_HarveyCtrlTrackBracketPt(&g_tRobotPadRunParameters.tRobotHavCtrlValue);
					gd_HarveyCtrlOutriggerPt(&g_tRobotPadRunParameters.tRobotHavCtrlValue);
				}
				else
				{
					ucPadRecvNumbsOld = g_tRobotPadRunParameters.ucRecvNumbs;
				}
			}
		}

		
		if(g_varAdc7606CalibrationFinish == _TRUE_)
		{
			g_varAdc7606CalibrationFinish = _FALSE_;
			g_tRobotStateVar.AnalogCalibrationMode = _FALSE_;
			gd_eth_robot_send(&gd_TCPSocketPad, (void *)&g_ucaAdcReturnData, sizeof(g_ucaAdcReturnData));

			/* 启动7606采集 */
			gd_AD7606StartRecord(100);
		}

		/* 自动完成通知 */
		ret_tx = tx_semaphore_get(&Sem_AutoFinish, TX_NO_WAIT);
		if(ret_tx == TX_SUCCESS)
		{
			g_tRobotRunParameters.tStateFlag.bSendDateToAiFlg = _false_;

			gd_RobotActionCtrlStop();

			if(g_tRobotAutoRunParameters.ucArmAutoRunIsTimeout == _false_)
			{
				ret_gd = gd_eth_robot_send(&gd_TCPSocketXav, (void *)ucaAutoFinishOk, 8);  /* 通知算法系统，本次控制完成 */
				log_info("%s --> Send AutoFinish Ok(%d).", __func__, ret_gd);
			}
			else
			{
				ret_gd = gd_eth_robot_send(&gd_TCPSocketXav, (void *)ucaAutoFinishError, 8);  /* 通知算法系统，本次控制失败 */
				log_info("%s --> Send AutoFinish Error(%d).", __func__, ret_gd);
			}
			/* 复位机器人自动运行结构体参数 */
			gd_InitRobotAutoRunParameter(&g_tRobotAutoRunParameters);

			g_tRobotRunParameters.tStateFlag.bSendDateToAiFlg = _true_;
		}

		/* 急停按钮按下（包括遥控终端急停按钮、PAD急停按钮） */
		if(g_tRobotRunParameters.tStateFlag.bRemoteEstopFlg == _true_ || g_tRobotRunParameters.tStateFlag.bPadEstopFlg == _true_ || g_tRobotRunParameters.tStateFlag.bSystemEstopFlg == _true_)
		{
			log_info("Estop is true");
			
			/* 停止当前动作：设置放大器输出信号为0，停止激光雷达底座油缸动作 */
			gd_RobotActionCtrlStop();
			/* 复位机器人自动运行结构体参数 */
			gd_InitRobotAutoRunParameter(&g_tRobotAutoRunParameters);

			/* 复位机器人哈威控制变量遥控终端结构体参数 */
			gd_InitRobotHavCtrlValParameter(&g_tRobotRunParameters.tRobotHavCtrlValue);
			/* 复位机器人哈威控制变量PAD结构体参数 */
			gd_InitRobotHavCtrlValParameter(&g_tRobotPadRunParameters.tRobotHavCtrlValue);		

			if(g_tRobotRunParameters.tStateFlag.bSystemEstopFlg == _true_)
				g_tRobotRunParameters.tStateFlag.bSystemEstopFlg = _false_;
		}

		if(g_tRobotRunParameters.tStateFlag.bAds12561FaultFlg == _true_)
		{
			g_tRobotRunParameters.tStateFlag.bAds12561FaultFlg = _false_;
			gd_ads1256_config(E_ADC1);
			ADS1256_StartScan(E_ADC1);
		}
		if(g_tRobotRunParameters.tStateFlag.bAds12562FaultFlg == _true_)
		{
			g_tRobotRunParameters.tStateFlag.bAds12562FaultFlg = _false_;
			gd_ads1256_config(E_ADC2);
			ADS1256_StartScan(E_ADC2);
		}
		if(g_tRobotRunParameters.tStateFlag.bAds12563FaultFlg == _true_)
		{
			g_tRobotRunParameters.tStateFlag.bAds12563FaultFlg = _false_;
			gd_ads1256_config(E_ADC3);
			ADS1256_StartScan(E_ADC3);
		}
		
		tx_thread_sleep(100);
	}
}

/*
*********************************************************************************************************
*   函 数 名: AppTaskEthRobot
*   功能说明: 消息处理，这里用作NetX网络任务处理
*   形    参: thread_input 是在创建该任务时传递的形参
*   返 回 值: 无
    优 先 级: 3
*********************************************************************************************************
*/
static void AppTaskEthRobot(ULONG thread_input)
{
	log_info("into %s.", __func__);

	NX_PARAMETER_NOT_USED(thread_input);

	/* 初始化netX以太网配置 */
	log_info("%s --> Start initializing Ethernet NeXDuo.", __func__);	
	gd_netx_config();
	log_info("%s --> End initializing Ethernet NeXDuo.", __func__);	
	
	/* 创建TCP SOCKET、绑定端口号、注册回调函数 */
	log_info("%s --> Start creating TCP Socket.", __func__);		
	gd_eth_robot();
	log_info("%s --> End creating TCP Socket.", __func__);	
	
	while(1)
	{
		tx_thread_sleep(2000);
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

	NX_PARAMETER_NOT_USED(thread_input);

	UINT ret_tx;
	int8_t ret_gd;
	uint8_t eth_recv_buf[64] = {0};
	uint32_t eth_recv_buf_bytes = 0;

	while(1)
	{
		ret_tx = tx_queue_receive(&QueueEthReceive, eth_recv_buf, 2000);
		if(ret_tx == TX_SUCCESS)
		{
#if 0
			App_Printf("\r\n%s --> QueueEthReceive[1] = %d\r\n", __func__, eth_recv_buf[0]);
			for(uint8_t i = 0; i < eth_recv_buf[0] + 1; i++)
				App_Printf("%.2X ", eth_recv_buf[i]);
#endif
			eth_recv_buf_bytes = eth_recv_buf[0];
			ret_gd = gd_ParseEthReceiveData(&eth_recv_buf[1], eth_recv_buf_bytes);
			if(ret_gd != 0)
			{
				log_error("%s --> gd_ParseEthReceiveData Error(%d).", __func__, ret_gd);
			}

			TX_MEMSET(eth_recv_buf, '\0', 64);
			eth_recv_buf_bytes = 0;
		}
		else if(ret_tx != 0x0A)
		{
			log_error("%s --> QueueEthReceive Receive Error(0x%.2X).", __func__, ret_tx);
		}

//		tx_event_flags_set(&EventGroup_Iwdg, BIT_4, TX_OR);
//		if(g_tPrintfFlg.bIwdgFeed == _true_)
//			log_trace("%s --> AppTaskEthRecv Feed BIT_4.", __func__);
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

	NX_PARAMETER_NOT_USED(thread_input);

	__IO static uint8_t PHYLinkState = _false_;
	
	uint8_t ucRetNetx = 0;
	
	tx_thread_sleep(6000);

	while(1)
	{
		if(g_tPrintfFlg.bEthPhyLink == _true_)
			log_trace("%s --> Status(2-Up 3-Down)=%d,SocketConnect(0-No 1-YES)=%d %d", __func__, g_ucDM9162LinkStatus, ucSocketXavNeedConnect, ucSocketPadNeedConnect);
		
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
				ucSocketXavNeedConnect = _true_;
				ucSocketPadNeedConnect = _true_;	

				/* 复位应用任务 */
				ucRetNetx = tx_thread_reset(&AppTaskEthRobotTCB);
				log_info("%s --> 15 0x%.2X.", __func__, ucRetNetx);		
				ucRetNetx = tx_thread_reset(&AppTaskEthRecvTCB);
				log_info("%s --> 16 0x%.2X.", __func__, ucRetNetx);	
				ucRetNetx = tx_thread_reset(&AppTaskEthLinkTCB);
				log_info("%s --> 17 0x%.2X.", __func__, ucRetNetx);	
				ucRetNetx = tx_thread_reset(&AppTaskSendToXavierTCB);
				log_info("%s --> 18 0x%.2X.", __func__, ucRetNetx);	

				ucRetNetx = tx_thread_resume(&AppTaskEthRobotTCB);
				log_info("%s --> 19 0x%.2X.", __func__, ucRetNetx);	
				ucRetNetx = tx_thread_resume(&AppTaskEthRecvTCB);
				log_info("%s --> 20 0x%.2X.", __func__, ucRetNetx);	
				ucRetNetx = tx_thread_resume(&AppTaskEthLinkTCB);
				log_info("%s --> 21 0x%.2X.", __func__, ucRetNetx);	
				ucRetNetx = tx_thread_resume(&AppTaskSendToXavierTCB);
				log_info("%s --> 22 0x%.2X.", __func__, ucRetNetx);	
			}
			break;
			
		/* 网线断开，终止应用任务 */
		case 3:
			if(PHYLinkState == _true_)
			{
				PHYLinkState = _false_;
				
				log_info("%s --> PHY Link is down.", __func__);
				
				ucSocketXavNeedConnect = _false_;
				ucSocketPadNeedConnect = _false_;

				/* 网线断开，停止所有油缸动作 */
				gd_RobotActionCtrlStop();
				/* 关闭传感器数据回传任务 */
				g_tRobotRunParameters.tStateFlag.bSendDateToAiFlg = _false_;

				nx_tcp_socket_disconnect(&gd_TCPSocketXav, 1000);
				nx_tcp_socket_disconnect(&gd_TCPSocketPad, 1000);	

				tx_queue_flush(&QueueEthReceive);
				
				/* 终止应用任务 */
				ucRetNetx =  tx_thread_terminate(&AppTaskEthRobotTCB);
				log_info("%s --> 1 0x%.2X.", __func__, ucRetNetx);		
				ucRetNetx =  tx_thread_terminate(&AppTaskEthRecvTCB);
				log_info("%s --> 2 0x%.2X.", __func__, ucRetNetx);	
				ucRetNetx =  tx_thread_terminate(&AppTaskEthLinkTCB);
				log_info("%s --> 3 0x%.2X.", __func__, ucRetNetx);	
				ucRetNetx =  tx_thread_terminate(&AppTaskSendToXavierTCB);
				log_info("%s --> 4 0x%.2X.", __func__, ucRetNetx);	
				
				/* 删除SOCKET连接和数据池 */
				ucRetNetx = nx_tcp_socket_disconnect(&gd_TCPSocketXav, 1000);
				log_info("%s --> 5 0x%.2X.", __func__, ucRetNetx);
				ucRetNetx = nx_tcp_socket_disconnect(&gd_TCPSocketPad, 1000);
				log_info("%s --> 6 0x%.2X.", __func__, ucRetNetx);

				ucRetNetx = nx_tcp_client_socket_unbind(&gd_TCPSocketXav);
				log_info("%s --> 7 0x%.2X.", __func__, ucRetNetx);
				ucRetNetx = nx_tcp_client_socket_unbind(&gd_TCPSocketPad);
				log_info("%s --> 8 0x%.2X.", __func__, ucRetNetx);

				ucRetNetx = nx_tcp_server_socket_unaccept(&gd_TCPSocketXav);
				log_info("%s --> 9 0x%.2X.", __func__, ucRetNetx);
				ucRetNetx = nx_tcp_server_socket_unaccept(&gd_TCPSocketPad);	
				log_info("%s --> 10 0x%.2X.", __func__, ucRetNetx);

				ucRetNetx = nx_tcp_socket_delete(&gd_TCPSocketXav);
				log_info("%s --> 11 0x%.2X.", __func__, ucRetNetx);
				ucRetNetx = nx_tcp_socket_delete(&gd_TCPSocketPad);	
				log_info("%s --> 12 0x%.2X.", __func__, ucRetNetx);

				ucRetNetx = nx_ip_delete(&ip_0);
				log_info("%s --> 13 0x%.2X.", __func__, ucRetNetx);
				ucRetNetx = nx_packet_pool_delete(&pool_0);
				log_info("%s --> 14 0x%.2X.", __func__, ucRetNetx);				
			}				
			break;
		default:
			break;

		}
		
		tx_event_flags_set(&EventGroup_Iwdg, BIT_5, TX_OR);
		if(g_tPrintfFlg.bIwdgFeed == _true_)
			log_trace("%s --> AppTaskPhyCheck Feed BIT_5.", __func__);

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
static void AppTaskEthLink(ULONG thread_input)
{
	log_info("into %s.", __func__);

	NX_PARAMETER_NOT_USED(thread_input);

	UINT ret_netx;
	ULONG ulSocketStateXav;
	ULONG ulSocketStatePad;
	NX_PACKET *response_ptr;

	while(1)
	{
		tx_thread_sleep(2000);

//		tx_event_flags_set(&EventGroup_Iwdg, BIT_6, TX_OR);
//		if(g_tPrintfFlg.bIwdgFeed == _true_)
//			log_trace("%s --> AppTaskEthLink Feed BIT_6.", __func__);

		if(g_ucDM9162LinkStatus != 2)
			continue;

#if 1/* TCPSocketXav */
		if(ucSocketXavNeedConnect == _false_)
		{
			ret_netx = nx_icmp_ping(&ip_0, IP_ADDRESS(118, 118, 100, 100), NULL, NULL, &response_ptr, 1000); /* NX_WAIT_FOREVER */
			if(ret_netx == NX_SUCCESS)
			{
				ucEthPingXavError = 0;
				if(g_tPrintfFlg.bEthPing == _true_)
					log_trace("%s --> Ping 118.118.100.100 Ok.", __func__);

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
				log_error("%s --> Ping 118.118.100.100 Error(0x%.2X).", __func__, ret_netx);
				ucEthPingXavError++;
				if(ucEthPingXavError >= 2)
				{
					ucEthPingXavError = 0;
					ucSocketXavNeedConnect = _true_;
					nx_tcp_socket_disconnect(&gd_TCPSocketXav, 1000);
				}
			}
			nx_packet_release(response_ptr);
		}
		else if(ucSocketXavNeedConnect == _true_)
		{
			/* 获取socket状态 */
			ret_netx = nx_tcp_socket_info_get(&gd_TCPSocketXav, NULL, NULL, NULL, NULL, NULL, NULL, NULL, &ulSocketStateXav, NULL, NULL, NULL);
			if(ret_netx == NX_SUCCESS)
			{
//				log_info("%s --> TCPSocketXav Get State Success.Code = %d.", __func__, ulSocketStateXav);
			}
			else
			{
				log_error("%s --> TCPSocketXav Get Info Error(0x%.2X).", __func__, ret_netx);
			}

			if(ulSocketStateXav != NX_TCP_CLOSED)
				nx_tcp_socket_disconnect(&gd_TCPSocketXav, 1000);

			if(ulSocketStateXav == NX_TCP_CLOSED)  /* NX_TCP_ESTABLISHED  NX_TCP_CLOSED */
			{
				/* 连接远程服务器 */
				ret_netx = nx_tcp_client_socket_connect(&gd_TCPSocketXav,   /* TCP SOCKET指针 */
				                                        TCP_SERVER_ADDRESS, /* 远程服务器IP地址 */
				                                        TCP_SERVER_PORT,    /* 远程服务器端口号 */
				                                        1000);               /* 连接远程服务器等待时间 NX_WAIT_FOREVER */
				if(ret_netx == NX_SUCCESS)
				{
					ucSocketXavNeedConnect = _false_;
					log_info("%s --> TCPSocketXav Connect Ok.", __func__);

					/* 启动传感器数据回传任务 */
					g_tRobotRunParameters.tStateFlag.bSendDateToAiFlg = _true_;
				}
				else
				{
					log_error("%s --> TCPSocketXav Connect Error(0x%.2X).", __func__, ret_netx);
				}
			}
		}
#endif

#if 1/* TCPSocketPad */
		if(ucSocketPadNeedConnect == _false_)
		{
			ret_netx = nx_icmp_ping(&ip_0, IP_ADDRESS(118, 118, 100, 102), NULL, NULL, &response_ptr, 1000); /* NX_WAIT_FOREVER */
			if(ret_netx == NX_SUCCESS)
			{
				ucEthPingPadError = 0;
				if(g_tPrintfFlg.bEthPing == _true_)
					log_trace("%s --> Ping 118.118.100.102 Ok.", __func__);
			}
			else
			{
				log_error("%s --> Ping 118.118.100.102 Error(0x%.2X).", __func__, ret_netx);
				ucEthPingPadError++;
				if(ucEthPingPadError >= 2)
				{
					ucEthPingPadError = 0;
					ucSocketPadNeedConnect = _true_;
					nx_tcp_socket_disconnect(&gd_TCPSocketPad, 1000);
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
//				log_info("%s --> TCPSocketPad Get State Success.Code = %d.", __func__, ulSocketStatePad);
			}
			else
			{
				log_error("%s --> TCPSocketPad Get Info Error(0x%.2X).", __func__, ret_netx);
			}

			if(ulSocketStatePad != NX_TCP_CLOSED)
				nx_tcp_socket_disconnect(&gd_TCPSocketPad, 1000);

			if(ulSocketStatePad == NX_TCP_CLOSED)  /* NX_TCP_ESTABLISHED  NX_TCP_CLOSED */
			{
				/* 连接远程服务器 */
				ret_netx = nx_tcp_client_socket_connect(&gd_TCPSocketPad,   /* TCP SOCKET指针 */
				                                        TCP_PAD_SERVER_ADDRESS, /* 远程服务器IP地址 */
				                                        TCP_PAD_SERVER_PORT,    /* 远程服务器端口号 */
				                                        1000);               /* 连接远程服务器等待时间 NX_WAIT_FOREVER */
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

	NX_PARAMETER_NOT_USED(thread_input);

	UINT ret_tx;
	int8_t ret_gd;
	uint8_t uart_recv_buf[64] = {0};
	uint8_t ucI = 0;
	uint8_t ucOBSCheck = 0;
	uint8_t ucOBSRanging = 0;
	uint8_t ucOBSNormalNumbs = 0;
	int16_t sAngleX = 0;
	int16_t sAngleY = 0;
	uint8_t ucRemoteNum = 0;

	tx_thread_sleep(4000);

	CLOSE_LIGHTS;

	/* 打开位移传感器电源 */
	OPEN_CYLINDER_DIST_POWER;
	tx_thread_sleep(200);

	/* 打开放大器电源 */
	OPEN_AMP_POWER;
	tx_thread_sleep(200);

	/* 打开倾角传感器电源 */
	OPEN_GUD90_POWER;
	tx_thread_sleep(200);

	/* 启动JY931 */
	START_JY931;
	tx_thread_sleep(200);
	
	/* 声光报警灯开启绿灯 */
	OPEN_ALARM_G;
	tx_thread_sleep(200);

	/* 启动7606采集 */
	gd_AD7606StartRecord(100);

	/* 打开遥控终端接收器电源 */
	OPEN_REMOTE_POWER;

    HAL_UART_Receive_DMA(&uart7handle, uart7_receive_type.usart_recv_buffer, USART_RECV_SIZE);
    __HAL_UART_ENABLE_IT(&uart7handle, UART_IT_IDLE);
    __HAL_UART_CLEAR_IDLEFLAG(&uart7handle);

    HAL_UART_Receive_DMA(&uart8handle, uart8_receive_type.usart_recv_buffer, USART_RECV_SIZE);	
    __HAL_UART_ENABLE_IT(&uart8handle, UART_IT_IDLE);
    __HAL_UART_CLEAR_IDLEFLAG(&uart8handle);

	while(1)
	{
		/*
		    usart_receive_buffer[0]：串口号
		    usart_receive_buffer[1]：串口接收到的数据长度
		    usart_receive_buffer[2]：串口实际接收到的数据起始位
		*/
		ret_tx = tx_queue_receive(&Queue_UsartReceive, uart_recv_buf, 2000);
		if(ret_tx == TX_SUCCESS)
		{
#if 0
			App_Printf("\r\n[AppTaskUartRecv]usart_receive_buffer[1] = %d\r\n", uart_recv_buf[1]);
			for(uint8_t i = 0; i < uart_recv_buf[1] + 2; i++)
				App_Printf("%.2X ", uart_recv_buf[i]);
#endif
			if(uart_recv_buf[0] == 0x01)  /* 串口1—TTL—调试 */
			{
#if USE_USART1_DEBUG
				if(g_tPrintfFlg.bUart1 == _true_)
				{
					log_trace("%s --> Usart1 Receive Data Bytes = %d", __func__, uart_recv_buf[1]);
					for(uint8_t i = 0; i < uart_recv_buf[1] + 2; i++)
						App_Printf("%.2X ", uart_recv_buf[i]);
					App_Printf("\r\n");
				}
#endif
				/* 串口 */
				if(uart_recv_buf[2] == 'U' && uart_recv_buf[3] == '1')
					g_tPrintfFlg.bUart1 = ~g_tPrintfFlg.bUart1;
				else if(uart_recv_buf[2] == 'U' && uart_recv_buf[3] == '2')
					g_tPrintfFlg.bUart2 = ~g_tPrintfFlg.bUart2;
				else if(uart_recv_buf[2] == 'U' && uart_recv_buf[3] == '3')
					g_tPrintfFlg.bUart3 = ~g_tPrintfFlg.bUart3;
				else if(uart_recv_buf[2] == 'U' && uart_recv_buf[3] == '4')
					g_tPrintfFlg.bUart4 = ~g_tPrintfFlg.bUart4;
				else if(uart_recv_buf[2] == 'U' && uart_recv_buf[3] == '5')
					g_tPrintfFlg.bUart5 = ~g_tPrintfFlg.bUart5;
				else if(uart_recv_buf[2] == 'U' && uart_recv_buf[3] == '6')
					g_tPrintfFlg.bUart6 = ~g_tPrintfFlg.bUart6;
				else if(uart_recv_buf[2] == 'U' && uart_recv_buf[3] == '7')
					g_tPrintfFlg.bUart7 = ~g_tPrintfFlg.bUart7;
				else if(uart_recv_buf[2] == 'U' && uart_recv_buf[3] == '8')
					g_tPrintfFlg.bUart8 = ~g_tPrintfFlg.bUart8;
				/* 以太网 */
				else if(uart_recv_buf[2] == 'E' && uart_recv_buf[3] == '1')
					g_tPrintfFlg.bEthPing = ~g_tPrintfFlg.bEthPing;
				else if(uart_recv_buf[2] == 'E' && uart_recv_buf[3] == '2')
					g_tPrintfFlg.bEthGateway = ~g_tPrintfFlg.bEthGateway;
				else if(uart_recv_buf[2] == 'E' && uart_recv_buf[3] == '3')
					g_tPrintfFlg.bEthPhyLink = ~g_tPrintfFlg.bEthPhyLink;
				else if(uart_recv_buf[2] == 'E' && uart_recv_buf[3] == '4')
					g_tPrintfFlg.bEthRecv = ~g_tPrintfFlg.bEthRecv;
				/* 通信外设 */
				else if(uart_recv_buf[2] == 'C' && uart_recv_buf[3] == '1')
					g_tPrintfFlg.bCan1 = ~g_tPrintfFlg.bCan1;
				else if(uart_recv_buf[2] == 'C' && uart_recv_buf[3] == '2')
					g_tPrintfFlg.bCan2 = ~g_tPrintfFlg.bCan2;
				else if(uart_recv_buf[2] == 'A' && uart_recv_buf[3] == '1')
					g_tPrintfFlg.bAdc1 = ~g_tPrintfFlg.bAdc1;
				else if(uart_recv_buf[2] == 'A' && uart_recv_buf[3] == '2')
					g_tPrintfFlg.bAdc2 = ~g_tPrintfFlg.bAdc2;
				else if(uart_recv_buf[2] == 'A' && uart_recv_buf[3] == '3')
					g_tPrintfFlg.bAdc3 = ~g_tPrintfFlg.bAdc3;
				else if(uart_recv_buf[2] == 'A' && uart_recv_buf[3] == '4')
					g_tPrintfFlg.bAdc4 = ~g_tPrintfFlg.bAdc4;
				/* 系统应用 */
				else if(uart_recv_buf[2] == 'P' && uart_recv_buf[3] == '1' && uart_recv_buf[1] == 2)
					g_tPrintfFlg.bSystemTime = ~g_tPrintfFlg.bSystemTime;
				else if(uart_recv_buf[2] == 'P' && uart_recv_buf[3] == '2' && uart_recv_buf[1] == 2)
					g_tPrintfFlg.bIwdgFeed = ~g_tPrintfFlg.bIwdgFeed;
				else if(uart_recv_buf[2] == 'P' && uart_recv_buf[3] == '3' && uart_recv_buf[1] == 2)
					g_tPrintfFlg.bEnvCh4 = ~g_tPrintfFlg.bEnvCh4;
				else if(uart_recv_buf[2] == 'P' && uart_recv_buf[3] == '4' && uart_recv_buf[1] == 2)
					g_tPrintfFlg.bEnvTem = ~g_tPrintfFlg.bEnvTem;
				else if(uart_recv_buf[2] == 'P' && uart_recv_buf[3] == '5' && uart_recv_buf[1] == 2)
					g_tPrintfFlg.bEnvHum = ~g_tPrintfFlg.bEnvHum;
				else if(uart_recv_buf[2] == 'P' && uart_recv_buf[3] == '6' && uart_recv_buf[1] == 2)
					g_tPrintfFlg.bJy931 = ~g_tPrintfFlg.bJy931;
				else if(uart_recv_buf[2] == 'P' && uart_recv_buf[3] == '7' && uart_recv_buf[1] == 2)
					g_tPrintfFlg.bGud90 = ~g_tPrintfFlg.bGud90;
				else if(uart_recv_buf[2] == 'P' && uart_recv_buf[3] == '8' && uart_recv_buf[1] == 2)
					g_tPrintfFlg.bEncoder = ~g_tPrintfFlg.bEncoder;
				else if(uart_recv_buf[2] == 'P' && uart_recv_buf[3] == '9' && uart_recv_buf[1] == 2)
					g_tPrintfFlg.bObs = ~g_tPrintfFlg.bObs;
				else if(uart_recv_buf[2] == 'P' && uart_recv_buf[4] == '0' && uart_recv_buf[1] == 3)
					g_tPrintfFlg.bPutter = ~g_tPrintfFlg.bPutter;
				else if(uart_recv_buf[2] == 'P' && uart_recv_buf[4] == '1' && uart_recv_buf[1] == 3)
					g_tPrintfFlg.bStick = ~g_tPrintfFlg.bStick;
				else if(uart_recv_buf[2] == 'P' && uart_recv_buf[4] == '2' && uart_recv_buf[1] == 3)
					g_tPrintfFlg.bPad = ~g_tPrintfFlg.bPad;
				else if(uart_recv_buf[2] == 'P' && uart_recv_buf[4] == '3' && uart_recv_buf[1] == 3)
					g_tPrintfFlg.bArmSpeed = ~g_tPrintfFlg.bArmSpeed;

				else if(uart_recv_buf[2] == '1')
					gd_printf_remote_data(&g_tRemoteData);
				else if(uart_recv_buf[2] == '2')
					gd_PrintfHarveyCtrlValue(&g_tRobotRunParameters.tRobotHavCtrlValue);
				else if(uart_recv_buf[2] == '3')
					gd_CloseEncoder();

				else if(uart_recv_buf[2] == '4')
					gd_SetJy931AngleZero();
				else if(uart_recv_buf[2] == '6' && uart_recv_buf[3] == '5')
					gd_SetJy931SendFreq(5);
				else if(uart_recv_buf[2] == '6' && uart_recv_buf[3] == '6')
					gd_SetJy931SendFreq(10);
				else if(uart_recv_buf[2] == '6' && uart_recv_buf[3] == '7')
					gd_SetJy931SendFreq(20);

				else if(uart_recv_buf[2] == '7' && uart_recv_buf[3] == '0')
					gd_SetJy931AccFiltering(0);
				else if(uart_recv_buf[2] == '7' && uart_recv_buf[3] == '1')
					gd_SetJy931AccFiltering(100);
				else if(uart_recv_buf[2] == '7' && uart_recv_buf[3] == '2')
					gd_SetJy931AccFiltering(200);
				else if(uart_recv_buf[2] == '7' && uart_recv_buf[3] == '3')
					gd_SetJy931AccFiltering(500);
				else if(uart_recv_buf[2] == '7' && uart_recv_buf[3] == '4')
					gd_SetJy931AccFiltering(1000);

				else if(uart_recv_buf[2] == '8')
					gd_ReadJy931AccFiltering();

				else if(uart_recv_buf[2] == '9')
				{
					for(ucI = 0; ucI < 24; ucI++)
						log_info("%2d: %d,%d", ucI + 1, g_tAnalogCalibrationData.usAds1256Millivolt_4mA[ucI], g_tAnalogCalibrationData.usAds1256Millivolt_20mA[ucI]);

					for(ucI = 0; ucI < 8; ucI++)
						log_info("%2d: %d,%d", ucI + 1, g_tAnalogCalibrationData.usAD7606Millivolt_4mA[ucI], g_tAnalogCalibrationData.usAD7606Millivolt_20mA[ucI]);
				}
				else if(uart_recv_buf[2] == '=')
				{
#if 0 /* PID设置 */
					g_tRobotAutoRunParameters.ucArmAutoRunIsOk = _false_;
					gd_InitPidParameter();

					g_tLocationPid.Proportion = (float)((uart_recv_buf[3] << 8) | uart_recv_buf[4]) / 100;
					g_tLocationPid.Integral   = (float)((uart_recv_buf[5] << 8) | uart_recv_buf[6]) / 100;
					g_tLocationPid.Derivative = (float)((uart_recv_buf[7] << 8) | uart_recv_buf[8]) / 100;

					g_tSpeedPid.Proportion = (float)((uart_recv_buf[9] << 8) | uart_recv_buf[10]) / 100;
					g_tSpeedPid.Integral   = (float)((uart_recv_buf[11] << 8) | uart_recv_buf[12]) / 100;
					g_tSpeedPid.Derivative = (float)((uart_recv_buf[13] << 8) | uart_recv_buf[14]) / 100;

					log_info("\nLP=%.3f, LI=%.3f, LD=%.3f\nSP=%.3f, SI=%.3f, SD=%.3f", g_tLocationPid.Proportion, g_tLocationPid.Integral, g_tLocationPid.Derivative,
					         g_tSpeedPid.Proportion, g_tSpeedPid.Integral, g_tSpeedPid.Derivative);
#endif
				}

				else if(uart_recv_buf[2] == 'a')
				{
					gd_ads1256_config(E_ADC1);
					ADS1256_StartScan(E_ADC1);
				}
				else if(uart_recv_buf[2] == 'b')
				{
					gd_ads1256_config(E_ADC2);
					ADS1256_StartScan(E_ADC2);
				}
				else if(uart_recv_buf[2] == 'c')
				{
					gd_ads1256_config(E_ADC3);
					ADS1256_StartScan(E_ADC3);
				}
				else if(uart_recv_buf[2] == 'd')
				{
					ADS1256_StopScan(E_ADC1);
				}
				else if(uart_recv_buf[2] == 'e')
				{
					ADS1256_StopScan(E_ADC2);
				}
				else if(uart_recv_buf[2] == 'f')
				{
					ADS1256_StopScan(E_ADC3);
				}
				else if(uart_recv_buf[2] == 'g')
				{
					gd_StartEncoder();
				}				
				else if(uart_recv_buf[2] == 'h')
				{
					gd_CloseEncoder();
				}						
				
				else if(uart_recv_buf[2] == '*')
					DispTaskInfo();
				else if(uart_recv_buf[2] == '#')
					TX_MEMSET(&g_tPrintfFlg, 0, sizeof(PrintfFlg_T));
			}
			else if(uart_recv_buf[0] == 0x02)  /* 串口2—TTL—DAC1 */
			{
#if USE_USART2_DEBUG
				App_Printf("\r\nAppTaskUartRecv --> usart2 recv data bytes = %d\r\n", uart_recv_buf[1]);
				for(uint8_t i = 0; i < uart_recv_buf[1] + 2; i++)
					App_Printf("%.2X ", uart_recv_buf[i]);
#endif
			}
			else if(uart_recv_buf[0] == 0x03)  /* 串口3—RS485—4800—超声波传感器 */
			{
#if USE_USART3_DEBUG
				if(g_tPrintfFlg.bUart3 == _true_)
				{
					log_trace("%s --> Usart3 Receive Data Bytes = %d", __func__, uart_recv_buf[1]);
					for(uint8_t i = 0; i < uart_recv_buf[1] + 2; i++)
						App_Printf("%.2X ", uart_recv_buf[i]);
					App_Printf("\r\n");
				}
#endif
				for(ucI = 0; ucI < 8; ucI++)
				{
					if(uart_recv_buf[2] & (0x80 >> ucI))
						ucOBSCheck++;
				}

				if(ucOBSCheck % 2 == 1)
				{
					ucOBSRanging = uart_recv_buf[2] >> 1;
					if(ucOBSRanging <= 15)
					{
						/* 超声波探头检测到1.5米内存在物体 */
						OPEN_ALARM_F; /* 声光报警灯红灯闪烁 */
						ucOBSNormalNumbs = 0;
					}
					else
					{
						ucOBSNormalNumbs++;
						if(ucOBSNormalNumbs >= 60)
						{
							ucOBSNormalNumbs = 0;
							OPEN_ALARM_G;
						}
					}

					switch(g_tRobotRunParameters.ucOBSNumbs)
					{
					case 0:
						g_tRobotSensorData.ucFrontOBS1 = ucOBSRanging;
						break;
					case 1:
						g_tRobotSensorData.ucFrontOBS2 = ucOBSRanging;
						break;
					case 2:
						g_tRobotSensorData.ucRearOBS1 = ucOBSRanging;
						break;
					case 3:
						g_tRobotSensorData.ucRearOBS2 = ucOBSRanging;
						break;
					default:
						break;
					}
				}
				ucOBSCheck = 0;
				if(g_tPrintfFlg.bObs == _true_)
				{
					log_trace("%s --> OBS%d = %.1fm", __func__, g_tRobotRunParameters.ucOBSNumbs + 1, ucOBSRanging * 0.1);
				}

				if(++g_tRobotRunParameters.ucOBSNumbs == 4)
					g_tRobotRunParameters.ucOBSNumbs = 0;
				
				g_tRobotStateVar.OBSReceivedOk = _TRUE_;
			}
			else if(uart_recv_buf[0] == 0x04)  /* 串口4—TTL—DAC2 */
			{
#if USE_UART4_DEBUG
				App_Printf("\r\nAppTaskUartRecv --> uart4 recv data bytes = %d\r\n", uart_recv_buf[1]);
				for(uint8_t i = 0; i < uart_recv_buf[1] + 2; i++)
					App_Printf("%.2X ", uart_recv_buf[i]);
#endif
			}
			else if(uart_recv_buf[0] == 0x05)  /* 串口5—RS485—预留 */
			{
#if USE_UART5_DEBUG
				App_Printf("\r\nAppTaskUartRecv --> uart5 recv data bytes = %d\r\n", uart_recv_buf[1]);
				for(uint8_t i = 0; i < uart_recv_buf[1] + 2; i++)
					App_Printf("%.2X ", uart_recv_buf[i]);
#endif
			}
			else if(uart_recv_buf[0] == 0x06)  /* 串口6—TTL—115200—姿态传感器JY931 */
			{
#if USE_USART6_DEBUG
				if(g_tPrintfFlg.bUart6 == _true_)
				{
					log_trace("%s --> Usart6 Receive Data Bytes = %d", __func__, uart_recv_buf[1]);
					for(uint8_t i = 0; i < uart_recv_buf[1] + 2; i++)
						App_Printf("%.2X ", uart_recv_buf[i]);
					App_Printf("\r\n");
				}
#endif
				if(uart_recv_buf[1] == 22)
				{
					if(uart_recv_buf[3] == 0x51)
					{
						g_RobotAccX = (int16_t)((uart_recv_buf[5] << 8) + uart_recv_buf[4]) / 32768.0f * 16.0f;
						g_RobotAccY = (int16_t)((uart_recv_buf[7] << 8) + uart_recv_buf[6]) / 32768.0f * 16.0f;
						g_RobotAccZ = (int16_t)((uart_recv_buf[9] << 8) + uart_recv_buf[8]) / 32768.0f * 16.0f;
					}
					if(uart_recv_buf[14] == 0x53)
					{
						g_tRobotSensorData.AngleX = (int16_t)((uart_recv_buf[16] << 8) + uart_recv_buf[15]) / 32768.0f * 180.0f;
						g_tRobotSensorData.AngleY = (int16_t)((uart_recv_buf[18] << 8) + uart_recv_buf[17]) / 32768.0f * 180.0f;
						g_tRobotSensorData.AngleZ = (int16_t)((uart_recv_buf[20] << 8) + uart_recv_buf[19]) / 32768.0f * 180.0f;
					}

					if(g_tPrintfFlg.bJy931 == _true_)
					{
						log_trace("\nAngleX=%.3f°, AngleY=%.3f°, AngleZ=%.3f°\nAccelX=%.3fg,  AccelY=%.3fg,  AccelZ=%.3fg", g_tRobotSensorData.AngleX, g_tRobotSensorData.AngleY, g_tRobotSensorData.AngleZ, g_RobotAccX, g_RobotAccY, g_RobotAccZ);
					}
				}
			}
			else if(uart_recv_buf[0] == 0x07)  /* 串口7—RS485—57600—倾角传感器 */
			{
#if USE_UART7_DEBUG
				if(g_tPrintfFlg.bUart7 == _true_)
				{
					log_trace("%s --> Uart7 Receive Data Bytes = %d", __func__, uart_recv_buf[1]);
					for(uint8_t i = 0; i < uart_recv_buf[1] + 2; i++)
						App_Printf("%.2X ", uart_recv_buf[i]);
					App_Printf("\r\n");
				}
#endif
				if((uart_recv_buf[1] == 7) && (uart_recv_buf[2] == 0xAA) && (uart_recv_buf[3] == 0x55) && (gd_generate_add8(&uart_recv_buf[2], 7) == 0x00))
				{
					sAngleX = (uart_recv_buf[4] << 8) | uart_recv_buf[5];
					sAngleY = (uart_recv_buf[6] << 8) | uart_recv_buf[7];

					g_tRobotSensorData.AngleLidarX = sAngleX * 90.f / 32768.f;
					g_tRobotSensorData.AngleLidarY = sAngleY * 90.f / 32768.f;

#if 1 /* 到达限位角度后，自动停止雷达升降油缸动作 */
					/* 雷达视角下移（油缸伸出） */
					if(g_tRobotRunParameters.uc3DLidarCtrlState == 0x01)
					{
						if(g_tRobotSensorData.AngleLidarY > 64.0f)
						{
							CTRL_3DLIDAR_STOP;
						}
					}
					else if(g_tRobotRunParameters.uc3DLidarCtrlState == 0x02)
					{
						if(g_tRobotSensorData.AngleLidarY < 0.0f)
						{
							CTRL_3DLIDAR_STOP;
						}
					}
#endif
					if(g_tPrintfFlg.bGud90 == _true_)
					{
						log_trace("AngleLidarX = %.2f°, AngleLidarY = %.2f°", g_tRobotSensorData.AngleLidarX, g_tRobotSensorData.AngleLidarY);
					}
				}
			}
			else if(uart_recv_buf[0] == 0x08)  /* 串口8—RS232—本安型遥控接收器 */
			{
#if USE_UART8_DEBUG
				if(g_tPrintfFlg.bUart8 == _true_)
				{
					log_trace("%s --> Uart8 Receive Data Bytes = %d", __func__, uart_recv_buf[1]);
					for(uint8_t i = 0; i < uart_recv_buf[1] + 2; i++)
						App_Printf("%.2X ", uart_recv_buf[i]);
					App_Printf("\r\n");
				}
#endif
				ret_gd = gd_ParseRemoteReceivedData(&uart_recv_buf[2], uart_recv_buf[1]);
				if(ret_gd == 0)
				{
#if 0 /* 输出 p_remote_data_buff 的内存地址 */
					App_Printf("p_remote_data_buff = %x\r\n", (int)p_remote_data_t);
					gd_printf_remote_data(gd_GetRemoteData());
#endif
#if 0
					ret_tx = tx_queue_send(&Queue_ActionControl, &ptRemoteData, TX_NO_WAIT);
					if(ret_tx == TX_SUCCESS)
					{
//						log_info("%s --> Queue_ActionControl send ok.", __func__);
					}
					else
					{
						log_error("%s --> Queue_ActionControl Send Error(0x%.2X).", __func__, ret_tx);
					}
#endif
				}
				else /* -1表示数据长度不是24字节，-2表示BCC校验值错误，-3表示包头包尾值错误，-4表示通信断开*/
				{
					if(ret_gd == -4)
					{
						ucRemoteNum++;
						if(ucRemoteNum == 50)
						{
							ucRemoteNum = 0;
							log_error("%s --> gd_ParseRemoteReceivedData Error(%d).", __func__, ret_gd);
						}
					}
					else
						log_error("%s --> gd_ParseRemoteReceivedData Error(%d).", __func__, ret_gd);
				}
			}

			TX_MEMSET(uart_recv_buf, '\0', 64);
		} /* if (ret_tx == TX_SUCCESS) */
		else if(ret_tx != 0x0A)
		{
			log_error("%s --> Queue_UsartReceive Receive Error(0x%.2X).", __func__, ret_tx);
		}

		tx_event_flags_set(&EventGroup_Iwdg, BIT_7, TX_OR);
		if(g_tPrintfFlg.bIwdgFeed == _true_)
			log_trace("%s --> AppTaskUartRecv Feed BIT_7.", __func__);
	}
}

/*
*********************************************************************************************************
*   函 数 名: AppTaskActionControl
*   功能说明: 机器人遥控常规控制
*   形    参: thread_input 是在创建该任务时传递的形参
*   返 回 值: 无
    优 先 级: 8
*********************************************************************************************************
*/
static void AppTaskActionControl(ULONG thread_input)
{
	log_info("into %s.", __func__);

	NX_PARAMETER_NOT_USED(thread_input);

#if 0 /* 输出remote_data_buff的内存地址 */
	RemoteData_T remote_data_buff;
	int *p2 = (int *)&remote_data_buff;
	printf("p2 = %x\r\n", (int)p2);
#endif

	while(1)
	{
		tx_thread_sleep(2000);

		tx_event_flags_set(&EventGroup_Iwdg, BIT_8, TX_OR);
		if(g_tPrintfFlg.bIwdgFeed == _true_)
			log_trace("%s --> AppTaskActionControl Feed BIT_8.", __func__);
	}
}

/*
*********************************************************************************************************
*   函 数 名: AppTaskSpaceArmControl
*   功能说明: 遥控空间控制模式时，机械臂动作控制任务
*   形    参: thread_input 是在创建该任务时传递的形参
*   返 回 值: 无
    优 先 级: 9
*********************************************************************************************************
*/
static void AppTaskSpaceArmControl(ULONG thread_input)
{
	log_info("into %s.", __func__);

	NX_PARAMETER_NOT_USED(thread_input);

	UINT ret_tx;

	while(1)
	{
		ret_tx = tx_semaphore_get(&Semaphore, 3000);
		if(ret_tx == TX_SUCCESS)
		{
			if(g_tPrintfFlg.bAdc4 == _true_)
			{
				App_Printf("\r\n");
				log_trace("BigArmLength  = %dmm", g_tRobotSensorData.usBigArmCylinderDist);
				log_trace("ForeArmLength = %dmm", g_tRobotSensorData.usForeArmCylinderDist);
				log_trace("TescArmLength = %dmm", g_tRobotSensorData.usTescArmCylinderDist);
				log_trace("BucketLength  = %dmm", g_tRobotSensorData.usBucketCylinderDist);
				log_trace("OCLength      = %dmm", g_tRobotSensorData.ucOpenCloseCylinderDist);
			}
		}

		tx_event_flags_set(&EventGroup_Iwdg, BIT_9, TX_OR);
		if(g_tPrintfFlg.bIwdgFeed == _true_)
			log_trace("%s --> AppTaskSpaceArmControl Feed BIT_9.", __func__);
	}
}

extern FDCAN_HandleTypeDef hfdcan2;
/*
*********************************************************************************************************
*   函 数 名: AppTaskCanRecv
*   功能说明: CAN数据接收与解析处理任务
*   形    参: thread_input 是在创建该任务时传递的形参
*   返 回 值: 无
    优 先 级: 10
*********************************************************************************************************
*/
static void AppTaskCanRecv(ULONG thread_input)
{
	log_info("into %s.", __func__);

	NX_PARAMETER_NOT_USED(thread_input);

	UINT ret_tx;
	uint8_t ucI = 0;
	uint8_t ucaCanRecvBuf[12] = {0};
	uint32_t ulL = 0;
	uint32_t ulR = 0;

//	bsp_InitCan2();

	HAL_FDCAN_Start(&hfdcan2);	
	
	/* 启动编码器 */
//	gd_StartEncoder();

	while(1)
	{
		/*
			ucaCanRecvBuf[0]：接收的数据类型
			ucaCanRecvBuf[1]：CAN实际接收到的数据起始位
		*/
		ret_tx = tx_queue_receive(&Queue_CanRecv, ucaCanRecvBuf, 2000);
		if(ret_tx == TX_SUCCESS)
		{
#if 1
			if(g_tPrintfFlg.bCan2 == _true_)
			{
				log_trace("%s --> Can Receive Data Type = 0x%.2X.", __func__, ucaCanRecvBuf[0]);
				for(ucI = 1; ucI < 9; ucI++)
					App_Printf("%.2X ", ucaCanRecvBuf[ucI]);
				App_Printf("\r\n");
			}
#endif
			if(ucaCanRecvBuf[0] == 0x01) /* 甲烷CH4 */
			{
				g_tRobotSensorData.usEnvCh4 = (ucaCanRecvBuf[2] << 8) | ucaCanRecvBuf[1];
				if(g_tPrintfFlg.bEnvCh4 == _true_)
					log_trace("%s --> EnvCh4 = %d.", __func__, g_tRobotSensorData.usEnvCh4);
			}
			else if(ucaCanRecvBuf[0] == 0x02) /* 温度Temperature */
			{
				g_tRobotSensorData.usEnvTemperature = (ucaCanRecvBuf[2] << 8) | ucaCanRecvBuf[1];
				if(g_tPrintfFlg.bEnvTem == _true_)
					log_trace("%s --> EnvTemperature = %d.", __func__, g_tRobotSensorData.usEnvTemperature);
			}
			else if(ucaCanRecvBuf[0] == 0x03) /* 湿度Humidity */
			{
				g_tRobotSensorData.usEnvHumidity = (ucaCanRecvBuf[2] << 8) | ucaCanRecvBuf[1];
				if(g_tPrintfFlg.bEnvHum == _true_)
					log_trace("%s --> EnvHumidity = %d.", __func__, g_tRobotSensorData.usEnvHumidity);
			}
			else if(ucaCanRecvBuf[0] == 0x04) /* 左编码器LeftEncoder */
			{
				ulL++;
				g_tRobotSensorData.usLeftEncoderRpm = (ucaCanRecvBuf[6] << 8) | ucaCanRecvBuf[5] | (~ucaCanRecvBuf[7] << 15);
				if(g_tPrintfFlg.bEncoder == _true_)
					log_trace("%s --> LeftEncoderRpm = %d %d.", __func__, g_tRobotSensorData.usLeftEncoderRpm, ulL);
			}
			else if(ucaCanRecvBuf[0] == 0x05) /* 右编码器RightEncoder */
			{
				ulR++;
				g_tRobotSensorData.usRightEncoderRpm = (ucaCanRecvBuf[6] << 8) | ucaCanRecvBuf[5] | (~ucaCanRecvBuf[7] << 15);
				if(g_tPrintfFlg.bEncoder == _true_)
					log_trace("%s --> RightEncoderRpm = %d %d.", __func__, g_tRobotSensorData.usRightEncoderRpm, ulR);
			}

			TX_MEMSET(ucaCanRecvBuf, '\0', 12);
		} /* if (ret_tx == TX_SUCCESS) */
		else if(ret_tx != 0x0A)
		{
			log_error("%s --> Queue_CanRecv Receive Error(0x%.2X).", __func__, ret_tx);
		}

		tx_event_flags_set(&EventGroup_Iwdg, BIT_10, TX_OR);
		if(g_tPrintfFlg.bIwdgFeed == _true_)
			log_trace("%s --> Iwdg Feed BIT_10.", __func__);
	}
}

/*
*********************************************************************************************************
*   函 数 名: AppTaskSensorMonitor
*   功能说明: 传感器数据监测与处理任务
*   形    参: thread_input 是在创建该任务时传递的形参
*   返 回 值: 无
    优 先 级: 12
*********************************************************************************************************
*/
static void AppTaskSensorMonitor(ULONG thread_input)
{
	log_info("into %s.", __func__);

	NX_PARAMETER_NOT_USED(thread_input);

	UINT ret_tx;

	Ads1256Data_T tAds12561Data;
	Ads1256Data_T tAds12562Data;
	Ads1256Data_T tAds12563Data;

	int32_t iTemp;
	int32_t ADC1_Millivolt[8];
	int32_t ADC2_Millivolt[8];
	int32_t ADC3_Millivolt[8];

	uint8_t ucaOBSSendBuffer[4] = {0x83, 0x85, 0x86, 0x89};
	uint8_t ucOBSRecvTimeoutTimes = 0;

	tx_thread_sleep(7000);
	
#if OPEN_ADC1
	ADS1256_StartScan(E_ADC1);
#endif
#if OPEN_ADC2
	ADS1256_StartScan(E_ADC2);
#endif
#if OPEN_ADC3
	ADS1256_StartScan(E_ADC3);
#endif

	while(1)
	{
#if 1 /* 超声波探头 */
		if(g_tRobotStateVar.OBSReceivedOk == _TRUE_)
		{
			g_tRobotStateVar.OBSReceivedOk = _FALSE_;

			switch(g_tRobotRunParameters.ucOBSNumbs)
			{
			case 0:
				gd_usartx_send(usart3handle, (uint8_t *)&ucaOBSSendBuffer[0], 1);
				break;
			case 1:
				gd_usartx_send(usart3handle, (uint8_t *)&ucaOBSSendBuffer[1], 1);
				break;
			case 2:
				gd_usartx_send(usart3handle, (uint8_t *)&ucaOBSSendBuffer[2], 1);				
				break;
			case 3:
				gd_usartx_send(usart3handle, (uint8_t *)&ucaOBSSendBuffer[3], 1);			
				break;
			default:
				break;
			}
		}
		else if(g_tRobotStateVar.OBSReceivedOk == _FALSE_)
		{
			ucOBSRecvTimeoutTimes++;
			if(ucOBSRecvTimeoutTimes >= 17)
			{
				ucOBSRecvTimeoutTimes = 0;

				if(++g_tRobotRunParameters.ucOBSNumbs == 4)
					g_tRobotRunParameters.ucOBSNumbs = 0;
				g_tRobotStateVar.OBSReceivedOk = _TRUE_;
			}
		}
#endif
		ret_tx = tx_queue_receive(&Queue_ADS12561Receive, &tAds12561Data, 20);
		if(ret_tx == TX_SUCCESS)
		{
#if 1 /* ADC1 压力传感器：大臂、小臂、伸缩臂、属具铲斗 */
			if(g_tRobotStateVar.AnalogCalibrationMode != _TRUE_)
			{
				iTemp = ((int64_t)tAds12561Data.lCh1 * 2500000) / 4194303;
				ADC1_Millivolt[0] = (int32_t)(iTemp / 1000 - g_tAnalogCalibrationData.usAds1256Millivolt_4mA[0]); /* 电压值，单位mv */
				if(ADC1_Millivolt[0] < 0) ADC1_Millivolt[0] = 0;
				g_tRobotSensorData.usBigArmPress1 = (uint16_t)(ADC1_Millivolt[0] * g_tAnalogCoefficientData.usAds1256Coefficient[0]); /* kPa */

				iTemp = ((int64_t)tAds12561Data.lCh2 * 2500000) / 4194303;
				ADC1_Millivolt[1] = (int32_t)(iTemp / 1000 - g_tAnalogCalibrationData.usAds1256Millivolt_4mA[1]); /* 电压值，单位mv */
				if(ADC1_Millivolt[1] < 0) ADC1_Millivolt[1] = 0;
				g_tRobotSensorData.usBigArmPress2 = (uint16_t)(ADC1_Millivolt[1] * g_tAnalogCoefficientData.usAds1256Coefficient[1]); /* kPa */

				iTemp = ((int64_t)tAds12561Data.lCh3 * 2500000) / 4194303;
				ADC1_Millivolt[2] = (int32_t)(iTemp / 1000 - g_tAnalogCalibrationData.usAds1256Millivolt_4mA[2]); /* 电压值，单位mv */
				if(ADC1_Millivolt[2] < 0) ADC1_Millivolt[2] = 0;
				g_tRobotSensorData.usForeArmPress1 = (uint16_t)(ADC1_Millivolt[2] * g_tAnalogCoefficientData.usAds1256Coefficient[2]); /* kPa */

				iTemp = ((int64_t)tAds12561Data.lCh4 * 2500000) / 4194303;
				ADC1_Millivolt[3] = (int32_t)(iTemp / 1000 - g_tAnalogCalibrationData.usAds1256Millivolt_4mA[3]); /* 电压值，单位mv */
				if(ADC1_Millivolt[3] < 0) ADC1_Millivolt[3] = 0;
				g_tRobotSensorData.usForeArmPress2 = (uint16_t)(ADC1_Millivolt[3] * g_tAnalogCoefficientData.usAds1256Coefficient[3]); /* kPa */

				iTemp = ((int64_t)tAds12561Data.lCh5 * 2500000) / 4194303;
				ADC1_Millivolt[4] = (int32_t)(iTemp / 1000 - g_tAnalogCalibrationData.usAds1256Millivolt_4mA[4]); /* 电压值，单位mv */
				if(ADC1_Millivolt[4] < 0) ADC1_Millivolt[4] = 0;
				g_tRobotSensorData.usTescArmPress1 = (uint16_t)(ADC1_Millivolt[4] * g_tAnalogCoefficientData.usAds1256Coefficient[4]); /* kPa */

				iTemp = ((int64_t)tAds12561Data.lCh6 * 2500000) / 4194303;
				ADC1_Millivolt[5] = (int32_t)(iTemp / 1000 - g_tAnalogCalibrationData.usAds1256Millivolt_4mA[5]); /* 电压值，单位mv */
				if(ADC1_Millivolt[5] < 0) ADC1_Millivolt[5] = 0;
				g_tRobotSensorData.usTescArmPress2 = (uint16_t)(ADC1_Millivolt[5] * g_tAnalogCoefficientData.usAds1256Coefficient[5]); /* kPa */

				iTemp = ((int64_t)tAds12561Data.lCh7 * 2500000) / 4194303;
				ADC1_Millivolt[6] = (int32_t)(iTemp / 1000 - g_tAnalogCalibrationData.usAds1256Millivolt_4mA[6]); /* 电压值，单位mv */
				if(ADC1_Millivolt[6] < 0) ADC1_Millivolt[6] = 0;
				g_tRobotSensorData.usBucketPress1 = (uint16_t)(ADC1_Millivolt[6] * g_tAnalogCoefficientData.usAds1256Coefficient[6]); /* kPa */

				iTemp = ((int64_t)tAds12561Data.lCh8 * 2500000) / 4194303;
				ADC1_Millivolt[7] = (int32_t)(iTemp / 1000 - g_tAnalogCalibrationData.usAds1256Millivolt_4mA[7]); /* 电压值，单位mv */
				if(ADC1_Millivolt[7] < 0) ADC1_Millivolt[7] = 0;
				g_tRobotSensorData.usBucketPress2 = (uint16_t)(ADC1_Millivolt[7] * g_tAnalogCoefficientData.usAds1256Coefficient[7]); /* kPa */

				if(g_tPrintfFlg.bAdc1 == _true_)
				{
					App_Printf("\r\n");
					App_Printf("BigArmPress1  --> adc1(01):%d(%dmV) -- %dkPa\r\n", tAds12561Data.lCh1, ADC1_Millivolt[0], g_tRobotSensorData.usBigArmPress1);
					App_Printf("BigArmPress2  --> adc1(02):%d(%dmV) -- %dkPa\r\n", tAds12561Data.lCh2, ADC1_Millivolt[1], g_tRobotSensorData.usBigArmPress2);
					App_Printf("ForeArmPress1 --> adc1(03):%d(%dmV) -- %dkPa\r\n", tAds12561Data.lCh3, ADC1_Millivolt[2], g_tRobotSensorData.usForeArmPress1);
					App_Printf("ForeArmPress2 --> adc1(04):%d(%dmV) -- %dkPa\r\n", tAds12561Data.lCh4, ADC1_Millivolt[3], g_tRobotSensorData.usForeArmPress2);
					App_Printf("TescArmPress1 --> adc1(05):%d(%dmV) -- %dkPa\r\n", tAds12561Data.lCh5, ADC1_Millivolt[4], g_tRobotSensorData.usTescArmPress1);
					App_Printf("TescArmPress2 --> adc1(06):%d(%dmV) -- %dkPa\r\n", tAds12561Data.lCh6, ADC1_Millivolt[5], g_tRobotSensorData.usTescArmPress2);
					App_Printf("BucketPress1  --> adc1(07):%d(%dmV) -- %dkPa\r\n", tAds12561Data.lCh7, ADC1_Millivolt[6], g_tRobotSensorData.usBucketPress1);
					App_Printf("BucketPress2  --> adc1(08):%d(%dmV) -- %dkPa\r\n", tAds12561Data.lCh8, ADC1_Millivolt[7], g_tRobotSensorData.usBucketPress2);
				}
			}
			else
			{
				switch(g_usAdcCalibrationChannelID)
				{
				case 1:
					gd_Ads1256Calibration(1, tAds12561Data.lCh1);
					break;
				case 2:
					gd_Ads1256Calibration(2, tAds12561Data.lCh2);
					break;
				case 3:
					gd_Ads1256Calibration(3, tAds12561Data.lCh3);
					break;
				case 4:
					gd_Ads1256Calibration(4, tAds12561Data.lCh4);
					break;
				case 5:
					gd_Ads1256Calibration(5, tAds12561Data.lCh5);
					break;
				case 6:
					gd_Ads1256Calibration(6, tAds12561Data.lCh6);
					break;
				case 7:
					gd_Ads1256Calibration(7, tAds12561Data.lCh7);
					break;
				case 8:
					gd_Ads1256Calibration(8, tAds12561Data.lCh8);
					break;
				default:
					break;
				}
			}
#endif
		}

		ret_tx = tx_queue_receive(&Queue_ADS12562Receive, &tAds12562Data, 20);
		if(ret_tx == TX_SUCCESS)
		{
#if 1 /* ADC2 压力传感器：属具偏移、属具旋转、属具张合、底座旋转 */
			if(g_tRobotStateVar.AnalogCalibrationMode != _TRUE_)
			{
				iTemp = ((int64_t)tAds12562Data.lCh1 * 2500000) / 4194303;
				ADC2_Millivolt[0] = (int32_t)(iTemp / 1000 - g_tAnalogCalibrationData.usAds1256Millivolt_4mA[8]); /* 电压值，单位mv */
				if(ADC2_Millivolt[0] < 0) ADC2_Millivolt[0] = 0;
				g_tRobotSensorData.usOffsetPress1 = (uint16_t)(ADC2_Millivolt[0] * g_tAnalogCoefficientData.usAds1256Coefficient[8]); /* kPa */

				iTemp = ((int64_t)tAds12562Data.lCh2 * 2500000) / 4194303;
				ADC2_Millivolt[1] = (int32_t)(iTemp / 1000 - g_tAnalogCalibrationData.usAds1256Millivolt_4mA[9]); /* 电压值，单位mv */
				if(ADC2_Millivolt[1] < 0) ADC2_Millivolt[1] = 0;
				g_tRobotSensorData.usOffsetPress2 = (uint16_t)(ADC2_Millivolt[1] * g_tAnalogCoefficientData.usAds1256Coefficient[9]); /* kPa */

				iTemp = ((int64_t)tAds12562Data.lCh3 * 2500000) / 4194303;
				ADC2_Millivolt[2] = (int32_t)(iTemp / 1000 - g_tAnalogCalibrationData.usAds1256Millivolt_4mA[10]); /* 电压值，单位mv */
				if(ADC2_Millivolt[2] < 0) ADC2_Millivolt[2] = 0;
				g_tRobotSensorData.usGripperRotationPress1 = (uint16_t)(ADC2_Millivolt[2] * g_tAnalogCoefficientData.usAds1256Coefficient[10]); /* kPa */

				iTemp = ((int64_t)tAds12562Data.lCh4 * 2500000) / 4194303;
				ADC2_Millivolt[3] = (int32_t)(iTemp / 1000 - g_tAnalogCalibrationData.usAds1256Millivolt_4mA[11]); /* 电压值，单位mv */
				if(ADC2_Millivolt[3] < 0) ADC2_Millivolt[3] = 0;
				g_tRobotSensorData.usGripperRotationPress2 = (uint16_t)(ADC2_Millivolt[3] * g_tAnalogCoefficientData.usAds1256Coefficient[11]); /* kPa */

				iTemp = ((int64_t)tAds12562Data.lCh5 * 2500000) / 4194303;
				ADC2_Millivolt[4] = (int32_t)(iTemp / 1000 - g_tAnalogCalibrationData.usAds1256Millivolt_4mA[12]); /* 电压值，单位mv */
				if(ADC2_Millivolt[4] < 0) ADC2_Millivolt[4] = 0;
				g_tRobotSensorData.usOpenClosePress1 = (uint16_t)(ADC2_Millivolt[4] * g_tAnalogCoefficientData.usAds1256Coefficient[12]); /* kPa */

				iTemp = ((int64_t)tAds12562Data.lCh6 * 2500000) / 4194303;
				ADC2_Millivolt[5] = (int32_t)(iTemp / 1000 - g_tAnalogCalibrationData.usAds1256Millivolt_4mA[13]); /* 电压值，单位mv */
				if(ADC2_Millivolt[5] < 0) ADC2_Millivolt[5] = 0;
				g_tRobotSensorData.usOpenClosePress2 = (uint16_t)(ADC2_Millivolt[5] * g_tAnalogCoefficientData.usAds1256Coefficient[13]); /* kPa */

				iTemp = ((int64_t)tAds12562Data.lCh7 * 2500000) / 4194303;
				ADC2_Millivolt[6] = (int32_t)(iTemp / 1000 - g_tAnalogCalibrationData.usAds1256Millivolt_4mA[14]); /* 电压值，单位mv */
				if(ADC2_Millivolt[6] < 0) ADC2_Millivolt[6] = 0;
				g_tRobotSensorData.usBaseRotationPress1 = (uint16_t)(ADC2_Millivolt[6] * g_tAnalogCoefficientData.usAds1256Coefficient[14]); /* kPa */

				iTemp = ((int64_t)tAds12562Data.lCh8 * 2500000) / 4194303;
				ADC2_Millivolt[7] = (int32_t)(iTemp / 1000 - g_tAnalogCalibrationData.usAds1256Millivolt_4mA[15]); /* 电压值，单位mv */
				if(ADC2_Millivolt[7] < 0) ADC2_Millivolt[7] = 0;
				g_tRobotSensorData.usBaseRotationPress2 = (uint16_t)(ADC2_Millivolt[7] * g_tAnalogCoefficientData.usAds1256Coefficient[15]); /* kPa */

				if(g_tPrintfFlg.bAdc2 == _true_)
				{
					App_Printf("\r\n");
					App_Printf("OffsetPress1          --> adc2(01):%d(%dmV) -- %dkPa\r\n", tAds12562Data.lCh1, ADC2_Millivolt[0], g_tRobotSensorData.usOffsetPress1);
					App_Printf("OffsetPress2          --> adc2(02):%d(%dmV) -- %dkPa\r\n", tAds12562Data.lCh2, ADC2_Millivolt[1], g_tRobotSensorData.usOffsetPress2);
					App_Printf("GripperRotationPress1 --> adc2(03):%d(%dmV) -- %dkPa\r\n", tAds12562Data.lCh3, ADC2_Millivolt[2], g_tRobotSensorData.usGripperRotationPress1);
					App_Printf("GripperRotationPress2 --> adc2(04):%d(%dmV) -- %dkPa\r\n", tAds12562Data.lCh4, ADC2_Millivolt[3], g_tRobotSensorData.usGripperRotationPress2);
					App_Printf("OpenClosePress1       --> adc2(05):%d(%dmV) -- %dkPa\r\n", tAds12562Data.lCh5, ADC2_Millivolt[4], g_tRobotSensorData.usOpenClosePress1);
					App_Printf("OpenClosePress2       --> adc2(06):%d(%dmV) -- %dkPa\r\n", tAds12562Data.lCh6, ADC2_Millivolt[5], g_tRobotSensorData.usOpenClosePress2);
					App_Printf("BaseRotationPress1    --> adc2(07):%d(%dmV) -- %dkPa\r\n", tAds12562Data.lCh7, ADC2_Millivolt[6], g_tRobotSensorData.usBaseRotationPress1);
					App_Printf("BaseRotationPress2    --> adc2(08):%d(%dmV) -- %dkPa\r\n", tAds12562Data.lCh8, ADC2_Millivolt[7], g_tRobotSensorData.usBaseRotationPress2);
				}
			}
			else
			{
				switch(g_usAdcCalibrationChannelID)
				{
				case 9:
					gd_Ads1256Calibration(9, tAds12562Data.lCh1);
					break;
				case 10:
					gd_Ads1256Calibration(10, tAds12562Data.lCh2);
					break;
				case 11:
					gd_Ads1256Calibration(11, tAds12562Data.lCh3);
					break;
				case 12:
					gd_Ads1256Calibration(12, tAds12562Data.lCh4);
					break;
				case 13:
					gd_Ads1256Calibration(13, tAds12562Data.lCh5);
					break;
				case 14:
					gd_Ads1256Calibration(14, tAds12562Data.lCh6);
					break;
				case 15:
					gd_Ads1256Calibration(15, tAds12562Data.lCh7);
					break;
				case 16:
					gd_Ads1256Calibration(16, tAds12562Data.lCh8);
					break;
				default:
					break;
				}
			}
#endif
		}

		ret_tx = tx_queue_receive(&Queue_ADS12563Receive, &tAds12563Data, 20);
		if(ret_tx == TX_SUCCESS)
		{
#if 1 /* ADC3 压力传感器：液压总压力、防爆箱电源输入电流、防爆箱电源输入电压 */
			if(g_tRobotStateVar.AnalogCalibrationMode != _TRUE_)
			{
				iTemp = ((int64_t)tAds12563Data.lCh1 * 2500000) / 4194303;
				ADC3_Millivolt[0] = (int32_t)(iTemp / 1000 - g_tAnalogCalibrationData.usAds1256Millivolt_4mA[16]); /* 电压值，单位mv */
				if(ADC3_Millivolt[0] < 0) ADC3_Millivolt[0] = 0;
				g_tRobotSensorData.usTotalSystemPress = (uint16_t)(ADC3_Millivolt[0] * g_tAnalogCoefficientData.usAds1256Coefficient[16]); /* kPa */

				iTemp = ((int64_t)tAds12563Data.lCh2 * 2500000) / 4194303;
				ADC3_Millivolt[1] = (int32_t)(iTemp / 1000 - g_tAnalogCalibrationData.usAds1256Millivolt_4mA[17]); /* 电压值，单位mv */
				if(ADC3_Millivolt[1] < 0) ADC3_Millivolt[1] = 0;
				g_tRobotSensorData.usInputCurrent = (uint16_t)(ADC3_Millivolt[1] * g_tAnalogCoefficientData.usAds1256Coefficient[17]); /* mA */

				iTemp = ((int64_t)tAds12563Data.lCh3 * 2500000) / 4194303;
				ADC3_Millivolt[2] = (int32_t)(iTemp / 1000 - g_tAnalogCalibrationData.usAds1256Millivolt_4mA[18]); /* 电压值，单位mv */
				if(ADC3_Millivolt[2] < 0) ADC3_Millivolt[2] = 0;
				g_tRobotSensorData.usInputVoltage = (uint16_t)(ADC3_Millivolt[2] * g_tAnalogCoefficientData.usAds1256Coefficient[18]); /* mV */

				iTemp = ((int64_t)tAds12563Data.lCh4 * 2500000) / 4194303;
				ADC3_Millivolt[3] = iTemp / 1000; /* 电压值，单位mv */

				iTemp = ((int64_t)tAds12563Data.lCh5 * 2500000) / 4194303;
				ADC3_Millivolt[4] = iTemp / 1000; /* 电压值，单位mv */

				iTemp = ((int64_t)tAds12563Data.lCh6 * 2500000) / 4194303;
				ADC3_Millivolt[5] = iTemp / 1000; /* 电压值，单位mv */

				iTemp = ((int64_t)tAds12563Data.lCh7 * 2500000) / 4194303;
				ADC3_Millivolt[6] = iTemp / 1000; /* 电压值，单位mv */

				iTemp = ((int64_t)tAds12563Data.lCh8 * 2500000) / 4194303;
				ADC3_Millivolt[7] = iTemp / 1000; /* 电压值，单位mv */

				if(g_tPrintfFlg.bAdc3 == _true_)
				{
					App_Printf("\r\n");
					App_Printf("TotalSystemPress --> adc3(01):%d(%dmV) -- %dkPa\r\n", tAds12563Data.lCh1, ADC3_Millivolt[0], g_tRobotSensorData.usTotalSystemPress);
					App_Printf("InputCurrent     --> adc3(02):%d(%dmV) -- %dmA\r\n",  tAds12563Data.lCh2, ADC3_Millivolt[1], g_tRobotSensorData.usInputCurrent);
					App_Printf("InputVoltage     --> adc3(03):%d(%dmV) -- %dmV\r\n",  tAds12563Data.lCh3, ADC3_Millivolt[2], g_tRobotSensorData.usInputVoltage);
					App_Printf("Adc3_Voltage[4]  --> adc3(04):%d(%dmV)\r\n",          tAds12563Data.lCh4, ADC3_Millivolt[3]);
					App_Printf("Adc3_Voltage[5]  --> adc3(05):%d(%dmV)\r\n",          tAds12563Data.lCh5, ADC3_Millivolt[4]);
					App_Printf("Adc3_Voltage[6]  --> adc3(06):%d(%dmV)\r\n",          tAds12563Data.lCh6, ADC3_Millivolt[5]);
					App_Printf("Adc3_Voltage[7]  --> adc3(07):%d(%dmV)\r\n",          tAds12563Data.lCh7, ADC3_Millivolt[6]);
					App_Printf("Adc3_Voltage[8]  --> adc3(08):%d(%dmV)\r\n",          tAds12563Data.lCh8, ADC3_Millivolt[7]);
				}
			}
			else
			{
				switch(g_usAdcCalibrationChannelID)
				{
				case 17:
					gd_Ads1256Calibration(17, tAds12563Data.lCh1);
					break;
				case 18:
					gd_Ads1256Calibration(18, tAds12563Data.lCh2);
					break;
				case 19:
					gd_Ads1256Calibration(19, tAds12563Data.lCh3);
					break;
				case 20:
					gd_Ads1256Calibration(20, tAds12563Data.lCh4);
					break;
				case 21:
					gd_Ads1256Calibration(21, tAds12563Data.lCh5);
					break;
				case 22:
					gd_Ads1256Calibration(22, tAds12563Data.lCh6);
					break;
				case 23:
					gd_Ads1256Calibration(23, tAds12563Data.lCh7);
					break;
				case 24:
					gd_Ads1256Calibration(24, tAds12563Data.lCh8);
					break;
				default:
					break;
				}
			}
#endif
		}

		tx_event_flags_set(&EventGroup_Iwdg, BIT_12, TX_OR);
		if(g_tPrintfFlg.bIwdgFeed == _true_)
			log_trace("%s --> AppTaskSensorMonitor Feed BIT_12.", __func__);
	}
}

/*
*********************************************************************************************************
*   函 数 名: AppTaskSendToXavier
*   功能说明: 将传感数据定时发送至算法系统
*   形    参: thread_input 是在创建该任务时传递的形参
*   返 回 值: 无
    优 先 级: 13
*********************************************************************************************************
*/
static void AppTaskSendToXavier(ULONG thread_input)
{
	log_info("into %s.", __func__);

	NX_PARAMETER_NOT_USED(thread_input);

	uint16_t usCrc = 0;

	while(1)
	{
		if((g_tRobotRunParameters.tStateFlag.bSendDateToAiFlg == _true_) && (g_tRobotStateVar.AnalogCalibrationMode != _TRUE_))
		{
			usCrc = gd_CRC16_Modbus((uint8_t *)&g_tRobotSensorData, sizeof(g_tRobotSensorData) - 2);
			g_tRobotSensorData.tTail.ucCrcH = usCrc >> 8;
			g_tRobotSensorData.tTail.ucCrcL = usCrc;
			gd_eth_robot_send(&gd_TCPSocketXav, (void *)&g_tRobotSensorData, sizeof(g_tRobotSensorData));
			g_tRobotSensorData.tHead.ucNumbs++;

			tx_thread_sleep(400);
		}
		else
		{
			tx_thread_sleep(2000);
		}

//		tx_event_flags_set(&EventGroup_Iwdg, BIT_13, TX_OR);
//		if(g_tPrintfFlg.bIwdgFeed == _true_)
//			log_trace("%s --> AppTaskSendToXavier Feed BIT_13.", __func__);
	}
}

/*
****************************************************************************
* 函 数 名： gd_ParseEthReceiveData
* 功能说明： 解析以太网接收的数据
* 形    参： _recv_buff：待解析数据
*            _recv_length：待解析数据总长度
* 返 回 值： 无
****************************************************************************
*/
static int8_t gd_ParseEthReceiveData(uint8_t *_recv_buff, uint32_t _recv_length)
{
	__IO uint32_t recv_length = 0;
	__IO static uint8_t ucAutoModeReceiveNumbs = 0;
	__IO int8_t cLeftTrackValue = 0;
	__IO int8_t cRightTrackValue = 0;
	recv_length = _recv_length;

#if 1
	if(g_tPrintfFlg.bEthRecv == _true_)
	{
		log_debug("%s --> Eth Receive Data Bytes = %d", __func__, recv_length);
		for(uint8_t ucI = 0; ucI < recv_length; ucI++)
			App_Printf("%.2X ", _recv_buff[ucI]);
		App_Printf("\r\n");
	}
#endif

	/* 第一步：确认包头是否正确 */
	if((_recv_buff[0] == 0x47) && (_recv_buff[1] == 0x44))
	{
		/* 第二步：确认数据CRC16校验是否正确，这里是将接收到的数据包含CRC16值一起做CRC16，结果是0，表示正确接收 */
		if(gd_CRC16_Modbus(_recv_buff, recv_length) == 0x00)
		{
			/* 第三步：判断包类型和有效字节长度是否正确 */
#if 1 /* 与PAD端通信 */
			if((_recv_buff[4] == 0x21) && (_recv_buff[2] == 0x0B))
			{
#if 1 /* 解析机器人遥控指令（PAD->控制系统） */
				g_tRobotPadRunParameters.ucRecvNumbs++;

				if(g_tRemoteData.working_mode_state == REMOTE)
					return -4;

				/* 底座顺时针旋转 */
				if((_recv_buff[5] & 0x01) == 0x01)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("BaseRotation C");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sBaseRotation = BASE_ROTATION_MIN_CTRL_VAL_P;
				}
				/* 底座逆时针旋转 */
				else if((_recv_buff[5] & 0x02) == 0x02)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("BaseRotation CC");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sBaseRotation = -BASE_ROTATION_MIN_CTRL_VAL_N;
				}
				else
				{
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sBaseRotation = 0;
				}

				/* 大臂上升 */
				if((_recv_buff[5] & 0x04) == 0x04)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("BigArm UP");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sBigArm = -BIG_ARM_MIN_CTRL_VAL_P;
				}
				/* 大臂下降 */
				else if((_recv_buff[5] & 0x08) == 0x08)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("BigArm DOWN");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sBigArm = BIG_ARM_MIN_CTRL_VAL_N;
				}
				else
				{
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sBigArm = 0;
				}

				/* 小臂上升 */
				if((_recv_buff[5] & 0x10) == 0x10)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("ForeArm UP");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sForeArm = -FORE_ARM_MIN_CTRL_VAL_P;
				}
				/* 小臂下降 */
				else if((_recv_buff[5] & 0x20) == 0x20)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("ForeArm DOWN");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sForeArm = FORE_ARM_MIN_CTRL_VAL_N;
				}
				else
				{
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sForeArm = 0;
				}

				/* 伸缩臂伸出 */
				if((_recv_buff[5] & 0x40) == 0x40)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("TescArm EXTERN");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sTescArm = TESC_ARM_MIN_CTRL_VAL_P;
				}
				/* 伸缩臂收回 */
				else if((_recv_buff[5] & 0x80) == 0x80)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("TescArm RETURN");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sTescArm = -TESC_ARM_MIN_CTRL_VAL_N;
				}
				else
				{
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sTescArm = 0;
				}

				/* 铲斗上升 */
				if((_recv_buff[6] & 0x01) == 0x01)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("Bucket UP");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sBucket = BUCKET_MIN_CTRL_VAL_P;
				}
				/* 铲斗下降 */
				else if((_recv_buff[6] & 0x02) == 0x02)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("Bucket Down");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sBucket = -BUCKET_MIN_CTRL_VAL_N;
				}
				else
				{
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sBucket = 0;
				}

				/* 属具顺时针旋转 */
				if((_recv_buff[6] & 0x04) == 0x04)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("GripperRotation C");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sGripperRotation = -GRIPPER_ROTATION_MIN_CTRL_VAL_P;
				}
				/* 属具逆时针旋转 */
				else if((_recv_buff[6] & 0x08) == 0x08)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("GripperRotation CC");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sGripperRotation = GRIPPER_ROTATION_MIN_CTRL_VAL_N;
				}
				else
				{
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sGripperRotation = 0;
				}

				/* 属具左偏 */
				if((_recv_buff[6] & 0x10) == 0x10)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("Offset Left");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sOffset = -150;
				}
				/* 属具右偏 */
				else if((_recv_buff[6] & 0x20) == 0x20)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("Offset Right");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sOffset = OFFSET_MIN_CTRL_VAL_N;
				}
				else
				{
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sOffset = 0;
				}

				/* 夹手张开 */
				if((_recv_buff[6] & 0x40) == 0x40)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("Gripper Open");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sOpenClose = OPEN_CLOSE_MIN_CTRL_VAL_P;
				}
				/* 夹手闭合 */
				else if((_recv_buff[6] & 0x80) == 0x80)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("Gripper Close");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sOpenClose = -OPEN_CLOSE_MIN_CTRL_VAL_N;
				}
				else
				{
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sOpenClose = 0;
				}

				/* 前（左）支腿伸出 */
				if((_recv_buff[7] & 0x01) == 0x01)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("FrontLeg Extern");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sLeftOutriggerH = LEFT_OUTRIGGER_H_MIN_CTRL_VAL_P;
				}
				/* 前（左）支腿收回 */
				else if((_recv_buff[7] & 0x02) == 0x02)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("FrontLeg Return");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sLeftOutriggerH = -LEFT_OUTRIGGER_H_MIN_CTRL_VAL_N;
				}
				else
				{
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sLeftOutriggerH = 0;
				}

				/* 前（左）支腿下放 */
				if((_recv_buff[7] & 0x04) == 0x04)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("FrontLeg Down");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sLeftOutriggerV = LEFT_OUTRIGGER_V_MIN_CTRL_VAL_P;
				}
				/* 前（左）支腿上升 */
				else if((_recv_buff[7] & 0x08) == 0x08)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("FrontLeg Up");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sLeftOutriggerV = -LEFT_OUTRIGGER_V_MIN_CTRL_VAL_N;
				}
				else
				{
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sLeftOutriggerV = 0;
				}

				/* 后（右）支腿伸出 */
				if((_recv_buff[7] & 0x10) == 0x10)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("RearLeg Extern");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sRightOutriggerH = RIGHT_OUTRIGGER_H_MIN_CTRL_VAL_P;
				}
				/* 后（右）支腿收回 */
				else if((_recv_buff[7] & 0x20) == 0x20)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("RearLeg Return");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sRightOutriggerH = -RIGHT_OUTRIGGER_H_MIN_CTRL_VAL_N;
				}
				else
				{
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sRightOutriggerH = 0;
				}

				/* 后（右）支腿下放 */
				if((_recv_buff[7] & 0x40) == 0x40)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("RearLeg Down");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sRightOutriggerV = RIGHT_OUTRIGGER_V_MIN_CTRL_VAL_P;
				}
				/* 后（右）支腿上升 */
				else if((_recv_buff[7] & 0x80) == 0x80)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("RearLeg Up");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sRightOutriggerV = -RIGHT_OUTRIGGER_V_MIN_CTRL_VAL_N;
				}
				else
				{
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sRightOutriggerV = 0;
				}

				/* 工装支架伸出 */
				if((_recv_buff[8] & 0x01) == 0x01)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("Bracket Extern");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sBracket = BRACKET_MIN_CTRL_VAL_P;
				}
				/* 工装支架收回 */
				else if((_recv_buff[8] & 0x02) == 0x02)
				{
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("Bracket Return");
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sBracket = -BRACKET_MIN_CTRL_VAL_N;
				}
				else
				{
					g_tRobotPadRunParameters.tRobotHavCtrlValue.sBracket = 0;
				}

				/* 控制三维激光雷达升降油缸伸出 */
				if((_recv_buff[8] & 0x04) == 0x04)
				{
					CTRL_3DLIDAR_EXTEND;
					g_tRobotRunParameters.uc3DLidarCtrlState = 0x01;
				}
				/* 控制三维激光雷达升降油缸收回 */
				else if((_recv_buff[8] & 0x08) == 0x08)
				{
					CTRL_3DLIDAR_RETRACT;
					g_tRobotRunParameters.uc3DLidarCtrlState = 0x02;
				}
				/* 停止三维激光雷达升降油缸动作 */
				else
				{
					CTRL_3DLIDAR_STOP;
					g_tRobotRunParameters.uc3DLidarCtrlState = 0x00;
				}

//                /* 无 */
//                if ((_recv_buff[8] & 0x10) == 0x10 ? 1 : 0) log_info("None");
//                /* 无 */
//                if ((_recv_buff[8] & 0x20) == 0x20 ? 1 : 0) log_info("None");
//                /* 无 */
//                if ((_recv_buff[8] & 0x40) == 0x40 ? 1 : 0) log_info("None");
//                /* 无 */
//                if ((_recv_buff[8] & 0x80) == 0x80 ? 1 : 0) log_info("None");

				/* 近光灯开启 */
				if((_recv_buff[9] & 0x01) == 0x01)
				{
					OPEN_LOW_LIGHTS;
				}
				/* 远光灯开启 */
				else if((_recv_buff[9] & 0x02) == 0x02)
				{
					OPEN_HIGH_LIGHTS;
				}
				/* 关闭远近光灯 */
				else
				{
					CLOSE_LIGHTS;
				}

				/* 报警灯开启 */
				if((_recv_buff[9] & 0x04) == 0x04 ? 1 : 0)
				{
					OPEN_ALARM_F;
				}
				else
				{
					OPEN_ALARM_G;
				}

				/* 语音报警开启 */
				if((_recv_buff[9] & 0x08) == 0x08 ? 1 : 0)
					gd_eth_robot_send(&gd_TCPSocketXav, (void *)ucaVoiceAlarm, 8);
				else
					gd_eth_robot_send(&gd_TCPSocketXav, (void *)ucaVoiceClose, 8);

//                /* 无 */
//                if ((_recv_buff[9] & 0x10) == 0x10 ? 1 : 0) log_info("None");
//                /* 无 */
//                if ((_recv_buff[9] & 0x20) == 0x20 ? 1 : 0) log_info("None");
//                /* 无 */
//                if ((_recv_buff[9] & 0x40) == 0x40 ? 1 : 0) log_info("None");
//                /* 无 */
//                if ((_recv_buff[9] & 0x80) == 0x80 ? 1 : 0) log_info("None");

				cLeftTrackValue  = _recv_buff[10];
				if(g_tPrintfFlg.bPad == _true_)
					log_trace("cLeftTrackValue = %d", cLeftTrackValue);
				if(cLeftTrackValue == 0)
				{
					if(g_tRobotPadRunParameters.ucPutterValueLeftTrack != 0)
					{
						g_tRobotPadRunParameters.ucPutterValueLeftTrack = 0;
						g_tRobotPadRunParameters.tRobotHavCtrlValue.sLeftTrack = 0;
					}
				}
				else
				{
					g_tRobotPadRunParameters.ucPutterValueLeftTrack = gd_GetCtrlValue(abs(cLeftTrackValue),
																					  g_tRobotPadRunParameters.ucPutterValueLeftTrack,
																					  5,
																					  5.511811,
																					  (int16_t *)&g_tRobotPadRunParameters.tRobotHavCtrlValue.sLeftTrack,
																					  0);
					if(cLeftTrackValue > 0)  /* 前进时，控制信号为负 */
						g_tRobotPadRunParameters.tRobotHavCtrlValue.sLeftTrack = -g_tRobotPadRunParameters.tRobotHavCtrlValue.sLeftTrack;
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("Left Track: %d %d %d %f %d", abs(cLeftTrackValue), g_tRobotPadRunParameters.ucPutterValueLeftTrack, 5, 5.511811, g_tRobotPadRunParameters.tRobotHavCtrlValue.sLeftTrack);
				}

				cRightTrackValue = _recv_buff[11];
				if(g_tPrintfFlg.bPad == _true_)
					log_trace("cRightTrackValue = %d", cRightTrackValue);
				if(cRightTrackValue == 0)
				{
					if(g_tRobotPadRunParameters.ucPutterValueRightTrack != 0)
					{
						g_tRobotPadRunParameters.ucPutterValueRightTrack = 0;
						g_tRobotPadRunParameters.tRobotHavCtrlValue.sRightTrack = 0;
					}
				}
				else
				{
					g_tRobotPadRunParameters.ucPutterValueRightTrack = gd_GetCtrlValue(abs(cRightTrackValue),
																					   g_tRobotPadRunParameters.ucPutterValueRightTrack,
																					   5,
																					   5.511811,
																					   (int16_t *)&g_tRobotPadRunParameters.tRobotHavCtrlValue.sRightTrack,
																					   0);
					if(cRightTrackValue > 0)  /* 前进时，控制信号为负 */
						g_tRobotPadRunParameters.tRobotHavCtrlValue.sRightTrack = -g_tRobotPadRunParameters.tRobotHavCtrlValue.sRightTrack;
					if(g_tPrintfFlg.bPad == _true_)
						log_trace("Right Track: %d %d %d %f %d", abs(cRightTrackValue), g_tRobotPadRunParameters.ucPutterValueRightTrack, 5, 5.511811, g_tRobotPadRunParameters.tRobotHavCtrlValue.sRightTrack);
				}

				gd_HarveyCtrlBigForeTescBucketPt(&g_tRobotPadRunParameters.tRobotHavCtrlValue);
				gd_HarveyCtrlOffsetGripperROpenCloseBaseRPt(&g_tRobotPadRunParameters.tRobotHavCtrlValue);
				gd_HarveyCtrlTrackBracketPt(&g_tRobotPadRunParameters.tRobotHavCtrlValue);
				gd_HarveyCtrlOutriggerPt(&g_tRobotPadRunParameters.tRobotHavCtrlValue);
#endif
			}
			else if((_recv_buff[4] == 0x22) && (_recv_buff[2] == 0x0A))
			{
#if 0 /* 心跳包 */
				g_tSystemTime.ucYear  = _recv_buff[5];
				g_tSystemTime.ucMonth = _recv_buff[6];
				g_tSystemTime.ucDay   = _recv_buff[7];
				g_tSystemTime.ucHour  = _recv_buff[8];
				g_tSystemTime.ucMin   = _recv_buff[9];
				g_tSystemTime.ucSec   = _recv_buff[10];
#endif
			}
			else if((_recv_buff[4] == 0x23) && (_recv_buff[2] == 0x06))
			{
#if 1 /* 模拟量校准指令 */
				g_usAdcCalibrationChannelID = _recv_buff[5];
				g_ucAdcCalibrationValue = _recv_buff[6];
				log_info("ID = %d, ValueType = %d", g_usAdcCalibrationChannelID, g_ucAdcCalibrationValue);

				if((g_ucAdcCalibrationValue > 0) && (g_ucAdcCalibrationValue <= 2))
				{
					ADS1256_StopScan(E_ADC1);
					ADS1256_StopScan(E_ADC2);
					ADS1256_StopScan(E_ADC3);
					gd_AD7606StopRecord();

					if((g_usAdcCalibrationChannelID > 0) && (g_usAdcCalibrationChannelID <= 24))
					{
						if(g_usAdcCalibrationChannelID > 0 && g_usAdcCalibrationChannelID <= 8)
							ADS1256_StartScan(E_ADC1);
						else if(g_usAdcCalibrationChannelID > 8 && g_usAdcCalibrationChannelID <= 16)
							ADS1256_StartScan(E_ADC2);
						else if(g_usAdcCalibrationChannelID > 16 && g_usAdcCalibrationChannelID <= 24)
							ADS1256_StartScan(E_ADC3);

						log_info("ADS1256 CH%d-4mA/20mA = %dmV/%dmV", g_usAdcCalibrationChannelID, g_tAnalogCalibrationData.usAds1256Millivolt_4mA[g_usAdcCalibrationChannelID - 1], g_tAnalogCalibrationData.usAds1256Millivolt_20mA[g_usAdcCalibrationChannelID - 1]);
					}
					else if((g_usAdcCalibrationChannelID > 24) && (g_usAdcCalibrationChannelID <= 32))
					{
						gd_AD7606StartRecord(100);
						log_info("AD7606 CH%d(%d)-4mA/20mA = %dmV/%dmV", g_usAdcCalibrationChannelID, g_usAdcCalibrationChannelID - 24, g_tAnalogCalibrationData.usAD7606Millivolt_4mA[g_usAdcCalibrationChannelID - 25], g_tAnalogCalibrationData.usAD7606Millivolt_20mA[g_usAdcCalibrationChannelID - 25]);
					}
					else
					{
						ADS1256_StartScan(E_ADC1);
						ADS1256_StartScan(E_ADC2);
						ADS1256_StartScan(E_ADC3);
						gd_AD7606StartRecord(100);
						return -20;
					}

					g_ucaAdcReturnData[5] = g_usAdcCalibrationChannelID;
					g_ucaAdcReturnData[6] = g_ucAdcCalibrationValue;
					g_tRobotStateVar.AnalogCalibrationMode = _TRUE_;
				}
#endif
			}
			else if((_recv_buff[4] == 0x24) && (_recv_buff[2] == 0x06))
			{
#if 1 /* 模拟量校准保存指令 */
				ADS1256_StopScan(E_ADC1);
				ADS1256_StopScan(E_ADC2);
				ADS1256_StopScan(E_ADC3);
				gd_AD7606StopRecord();
				/* 擦除扇区，向扇区写入数据 */
				gd_bsp_EraseCpuFlash((uint32_t)para_flash_area);
				gd_bsp_WriteCpuFlash((uint32_t)para_flash_area, (uint8_t *)&g_tAnalogCalibrationData, sizeof(AnalogCalibrationData_T));
				gd_eth_robot_send(&gd_TCPSocketPad, (void *)&g_ucaAdcSaveReturnData, sizeof(g_ucaAdcSaveReturnData));
#endif
			}
#endif

#if 1 /* 与算法控制器通信 */
			else if((_recv_buff[4] == 0x80) && (_recv_buff[2] == 0x05))
			{
#if 1 /* 指令急停 */
				if(_recv_buff[5] == 0x01)
				{
					/* 急停按下 */
					g_tRobotRunParameters.tStateFlag.bPadEstopFlg = _true_;
				}
				else if(_recv_buff[5] == 0x02)
				{
					/* 急停恢复 */
					g_tRobotRunParameters.tStateFlag.bPadEstopFlg = _false_;
				}
#endif
			}
			else if((_recv_buff[4] == 0xFE) && (_recv_buff[2] == 0x13))
			{
#if 1 /* 智能辅助控制 */
//				if(ucAutoModeReceiveNumbs == _recv_buff[3]) /* 判断包计数是否正确 */
//				{
				if(g_tRobotAutoRunParameters.ucArmAutoIsRunning == _false_ && g_tRemoteData.working_mode_state != REMOTE && g_tRobotRunParameters.tStateFlag.bRemoteEstopFlg == _false_ && g_tRobotRunParameters.tStateFlag.bPadEstopFlg == _false_)
				{
					ucAutoModeReceiveNumbs++;
					g_tRobotAutoRunParameters.usBigArmTargetLocation    = (_recv_buff[7] << 8)  | _recv_buff[8];
					g_tRobotAutoRunParameters.usForeArmTargetLocation   = (_recv_buff[9] << 8)  | _recv_buff[10];
					g_tRobotAutoRunParameters.usTescArmTargetLocation   = (_recv_buff[11] << 8) | _recv_buff[12];
					g_tRobotAutoRunParameters.usBucketTargetLocation    = (_recv_buff[13] << 8) | _recv_buff[14];
					g_tRobotAutoRunParameters.ucOpenCloseTargetLocation = _recv_buff[15];

					g_tRobotAutoRunParameters.usForwardTargetLocation   = (_recv_buff[16] << 8) | _recv_buff[17];
					g_tRobotAutoRunParameters.usBackTargetLocation      = (_recv_buff[18] << 8) | _recv_buff[19];

					if((g_tRobotAutoRunParameters.usBigArmTargetLocation > BigArmMaxLength) || (g_tRobotAutoRunParameters.usBigArmTargetLocation < 20))
						goto LabelAutoFault1;
					if((g_tRobotAutoRunParameters.usForeArmTargetLocation > ForeArmMaxLength) || (g_tRobotAutoRunParameters.usForeArmTargetLocation < 53))
						goto LabelAutoFault2;
					if((g_tRobotAutoRunParameters.usTescArmTargetLocation > TescArmMaxLength) || (g_tRobotAutoRunParameters.usTescArmTargetLocation < 18))
						goto LabelAutoFault3;
					if((g_tRobotAutoRunParameters.usBucketTargetLocation > BucketMaxLength) || (g_tRobotAutoRunParameters.usBucketTargetLocation < 18))
						goto LabelAutoFault4;
					if((g_tRobotAutoRunParameters.ucOpenCloseTargetLocation > OcMaxLength) || (g_tRobotAutoRunParameters.ucOpenCloseTargetLocation < 20))
						goto LabelAutoFault5;
					if(g_tRobotAutoRunParameters.usForwardTargetLocation != 0 && g_tRobotAutoRunParameters.usBackTargetLocation != 0)
						goto LabelAutoFault6;

					log_info("\nBigArmTarget=%d, ForeArmTarget=%d, TescArmTarget=%d, BuckTarget=%d, OpenCloseTarget=%d\nForwardTarget=%d, BackTarget=%d", g_tRobotAutoRunParameters.usBigArmTargetLocation,
					         g_tRobotAutoRunParameters.usForeArmTargetLocation, g_tRobotAutoRunParameters.usTescArmTargetLocation, g_tRobotAutoRunParameters.usBucketTargetLocation, g_tRobotAutoRunParameters.ucOpenCloseTargetLocation,
					         g_tRobotAutoRunParameters.usForwardTargetLocation, g_tRobotAutoRunParameters.usBackTargetLocation);

					/* 确认是否有需要完成的目标值 */
					if(g_tRobotAutoRunParameters.usBigArmTargetLocation != 0 || g_tRobotAutoRunParameters.usForeArmTargetLocation != 0 || g_tRobotAutoRunParameters.usTescArmTargetLocation != 0 ||
					        g_tRobotAutoRunParameters.usBucketTargetLocation != 0 || g_tRobotAutoRunParameters.ucOpenCloseTargetLocation != 0)
					{
						/* 启动机器人机械臂智能辅助控制 */
						g_tRobotAutoRunParameters.ucArmAutoIsRunning = _true_;
					}
					else
						g_tRobotAutoRunParameters.ucArmAutoIsRunning = _false_;

					/* 启动机器人履带行走智能辅助控制 */
					if((g_tRobotAutoRunParameters.usForwardTargetLocation != 0 || g_tRobotAutoRunParameters.usBackTargetLocation != 0) && (g_tRobotAutoRunParameters.ucArmAutoIsRunning == _false_))
					{
						/* 启动机器人行走智能辅助控制 */
						g_tRobotAutoRunParameters.ucTrackAutoIsRunning = _true_;
					}
					else
						g_tRobotAutoRunParameters.ucTrackAutoIsRunning = _false_;
				}
//				}
#endif
			}
			else if((_recv_buff[4] == 0xFD) && (_recv_buff[2] == 0x1A))
			{
#if 1 /* 心跳包 */
				g_tSystemTime.ucYear  = _recv_buff[5];
				g_tSystemTime.ucMonth = _recv_buff[6];
				g_tSystemTime.ucDay   = _recv_buff[7];
				g_tSystemTime.ucHour  = _recv_buff[8];
				g_tSystemTime.ucMin   = _recv_buff[9];
				g_tSystemTime.ucSec   = _recv_buff[10];

				if(g_tPrintfFlg.bSystemTime == _true_)
					log_trace("%s --> 20%02d-%02d-%02d %02d:%02d:%02d", __func__, g_tSystemTime.ucYear, g_tSystemTime.ucMonth, g_tSystemTime.ucDay, g_tSystemTime.ucHour, g_tSystemTime.ucMin, g_tSystemTime.ucSec);
#endif
			}
#endif
		}
		else if(_recv_buff[2] == 0X05 && (!_recv_buff[3]))  /* 终端固件升级-此指令无校验 */
		{
			log_info("%s --> System restart into BootLoader.", __func__);
			go_to_bootloader();
		}
		else
			return -2;
	}
	else
		return -1;

	return 0;

LabelAutoFault1:
	gd_RobotActionCtrlStop();
	return -10;
LabelAutoFault2:
	gd_RobotActionCtrlStop();
	return -11;
LabelAutoFault3:
	gd_RobotActionCtrlStop();
	return -12;
LabelAutoFault4:
	gd_RobotActionCtrlStop();
	return -13;
LabelAutoFault5:
	gd_RobotActionCtrlStop();
	return -14;
LabelAutoFault6:
	gd_RobotActionCtrlStop();
	return -15;
}

/*
****************************************************************************
* 函 数 名： gd_Ads1256Calibration
* 功能说明： 用于ADS1256模拟量基准值校准
* 形    参： _ucCH : 待校准通道
*            _lNewMillivolt : 最新采样值
*   返 回 值: -1：失败
*              0：成功
****************************************************************************
*/
static int8_t gd_Ads1256Calibration(uint8_t _ucCH, int32_t _lNewMillivolt)
{
	uint16_t usMillivolt = 0;

	g_ucAdcCalibrationCount++;
	if(g_ucAdcCalibrationCount == 1) return 1;

	usMillivolt = (((int64_t)_lNewMillivolt * 2500000) / 4194303) / 1000;
	log_info("%2d CH%d-%dmV", g_ucAdcCalibrationCount, _ucCH, usMillivolt);
	g_usAdcCalibrationMillivolt += usMillivolt;

	if(g_ucAdcCalibrationCount == 6)
	{
		g_ucAdcCalibrationCount = 0;

		g_usAdcCalibrationMillivolt /= 5;
		if(g_ucAdcCalibrationValue == 0x01)
			g_tAnalogCalibrationData.usAds1256Millivolt_4mA[_ucCH - 1] = g_usAdcCalibrationMillivolt;
		else if(g_ucAdcCalibrationValue == 0x02)
			g_tAnalogCalibrationData.usAds1256Millivolt_20mA[_ucCH - 1] = g_usAdcCalibrationMillivolt;

		g_ucaAdcReturnData[7] = g_usAdcCalibrationMillivolt >> 8;
		g_ucaAdcReturnData[8] = g_usAdcCalibrationMillivolt;

		uint16_t usModbusCheck = gd_CRC16_Modbus((uint8_t *)&g_ucaAdcReturnData[0], sizeof(g_ucaAdcReturnData) - 2);
		g_ucaAdcReturnData[9] = usModbusCheck >> 8;
		g_ucaAdcReturnData[10] = usModbusCheck;
		gd_eth_robot_send(&gd_TCPSocketPad, (void *)&g_ucaAdcReturnData, sizeof(g_ucaAdcReturnData));

		log_info("CH%d-4mA/20mA = %dmV/%dmV", _ucCH, g_tAnalogCalibrationData.usAds1256Millivolt_4mA[_ucCH - 1], g_tAnalogCalibrationData.usAds1256Millivolt_20mA[_ucCH - 1]);

		g_usAdcCalibrationMillivolt = 0;
		g_tRobotStateVar.AnalogCalibrationMode = _FALSE_;
	}
	return 0;
}

/*
****************************************************************************
* 函 数 名： gd_InitCalibration
* 功能说明： 初始化模拟量校准系数
* 形    参： 无
* 返 回 值:  无
****************************************************************************
*/
static void gd_InitCalibration(void)
{
#if 1 /* 从内部Flash中读取模拟量校准数据 */
	/* 读出内部Flash保存的校准数据 */
	g_tAnalogCalibrationData = *(AnalogCalibrationData_T *)((uint32_t)para_flash_area);

	/* 写入默认模拟量校准数据 */
	if(g_tAnalogCalibrationData.usAds1256Millivolt_4mA[0] == 0x00)
	{
		log_info("%s --> Start write default ADC calibration data.", __func__);

		for(uint8_t ucI = 0; ucI < 24; ucI++)
		{
			g_tAnalogCalibrationData.usAds1256Millivolt_4mA[ucI] = g_usAds1256MillivoltDefault_4mA[ucI];
			g_tAnalogCalibrationData.usAds1256Millivolt_20mA[ucI] = g_usAds1256MillivoltDefault_20mA[ucI];
		}

		for(uint8_t ucJ = 0; ucJ < 8; ucJ++)
		{
			g_tAnalogCalibrationData.usAD7606Millivolt_4mA[ucJ] = g_usAd7606MillivoltDefault_4mA[ucJ];
			g_tAnalogCalibrationData.usAD7606Millivolt_20mA[ucJ] = g_usAd7606MillivoltDefault_20mA[ucJ];
		}

		/* 擦除扇区 */
		gd_bsp_EraseCpuFlash((uint32_t)para_flash_area);
		/* 扇区写入数据 */
		gd_bsp_WriteCpuFlash((uint32_t)para_flash_area, (uint8_t *)&g_tAnalogCalibrationData, sizeof(AnalogCalibrationData_T));
		/* 读出内部Flash保存的校准数据 */
		g_tAnalogCalibrationData = *(AnalogCalibrationData_T *)((uint32_t)para_flash_area);
		
		log_info("%s --> Write default ADC calibration data finish.", __func__);
#endif
	}
#if 1 /* 计算校准系数：ADS12561 — 通道1 至 通道8 */
	g_tAnalogCoefficientData.usAds1256Coefficient[0] = (float)(PressMaxValue / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[0] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[0]));
	g_tAnalogCoefficientData.usAds1256Coefficient[1] = (float)(PressMaxValue / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[1] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[1]));
	g_tAnalogCoefficientData.usAds1256Coefficient[2] = (float)(PressMaxValue / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[2] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[2]));
	g_tAnalogCoefficientData.usAds1256Coefficient[3] = (float)(PressMaxValue / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[3] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[3]));
	g_tAnalogCoefficientData.usAds1256Coefficient[4] = (float)(PressMaxValue / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[4] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[4]));
	g_tAnalogCoefficientData.usAds1256Coefficient[5] = (float)(PressMaxValue / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[5] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[5]));
	g_tAnalogCoefficientData.usAds1256Coefficient[6] = (float)(PressMaxValue / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[6] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[6]));
	g_tAnalogCoefficientData.usAds1256Coefficient[7] = (float)(PressMaxValue / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[7] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[7]));
#endif
#if 1 /* 计算校准系数：ADS12562 — 通道9 至 通道 16 */
	g_tAnalogCoefficientData.usAds1256Coefficient[8] = (float)(PressMaxValue / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[8] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[8]));
	g_tAnalogCoefficientData.usAds1256Coefficient[9] = (float)(PressMaxValue / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[9] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[9]));
	g_tAnalogCoefficientData.usAds1256Coefficient[10] = (float)(PressMaxValue / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[10] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[10]));
	g_tAnalogCoefficientData.usAds1256Coefficient[11] = (float)(PressMaxValue / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[11] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[11]));
	g_tAnalogCoefficientData.usAds1256Coefficient[12] = (float)(PressMaxValue / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[12] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[12]));
	g_tAnalogCoefficientData.usAds1256Coefficient[13] = (float)(PressMaxValue / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[13] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[13]));
	g_tAnalogCoefficientData.usAds1256Coefficient[14] = (float)(PressMaxValue / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[14] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[14]));
	g_tAnalogCoefficientData.usAds1256Coefficient[15] = (float)(PressMaxValue / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[15] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[15]));
#endif
#if 1 /* 计算校准系数：ADS12563 — 通道17 至 通道 24 */
	g_tAnalogCoefficientData.usAds1256Coefficient[16] = (float)(PressMaxValue / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[16] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[16]));
	g_tAnalogCoefficientData.usAds1256Coefficient[17] = (float)(INPUT_CURRENT_MAX / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[17] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[17]));
	g_tAnalogCoefficientData.usAds1256Coefficient[18] = (float)(INPUT_VOLTAGE_MAX / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[18] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[18]));
	g_tAnalogCoefficientData.usAds1256Coefficient[19] = (float)(0 / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[19] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[19]));
	g_tAnalogCoefficientData.usAds1256Coefficient[20] = (float)(0 / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[20] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[20]));
	g_tAnalogCoefficientData.usAds1256Coefficient[21] = (float)(0 / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[21] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[21]));
	g_tAnalogCoefficientData.usAds1256Coefficient[22] = (float)(0 / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[22] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[22]));
	g_tAnalogCoefficientData.usAds1256Coefficient[23] = (float)(0 / ((float)g_tAnalogCalibrationData.usAds1256Millivolt_20mA[23] - (float)g_tAnalogCalibrationData.usAds1256Millivolt_4mA[23]));
#endif
#if 1 /* 计算校准系数：AD7606 — 通道1 至 通道 8 */
	g_tAnalogCoefficientData.usAD7606Coefficient[0] = (float)(BigArmMaxLength / ((float)g_tAnalogCalibrationData.usAD7606Millivolt_20mA[0] - (float)g_tAnalogCalibrationData.usAD7606Millivolt_4mA[0]));
	g_tAnalogCoefficientData.usAD7606Coefficient[1] = (float)(ForeArmMaxLength / ((float)g_tAnalogCalibrationData.usAD7606Millivolt_20mA[1] - (float)g_tAnalogCalibrationData.usAD7606Millivolt_4mA[1]));
	g_tAnalogCoefficientData.usAD7606Coefficient[2] = (float)(TescArmMaxLength / ((float)g_tAnalogCalibrationData.usAD7606Millivolt_20mA[2] - (float)g_tAnalogCalibrationData.usAD7606Millivolt_4mA[2]));
	g_tAnalogCoefficientData.usAD7606Coefficient[3] = (float)(BucketMaxLength / ((float)g_tAnalogCalibrationData.usAD7606Millivolt_20mA[3] - (float)g_tAnalogCalibrationData.usAD7606Millivolt_4mA[3]));
	g_tAnalogCoefficientData.usAD7606Coefficient[4] = (float)(OcMaxLength / ((float)g_tAnalogCalibrationData.usAD7606Millivolt_20mA[4] - (float)g_tAnalogCalibrationData.usAD7606Millivolt_4mA[4]));
	g_tAnalogCoefficientData.usAD7606Coefficient[5] = (float)(0 / ((float)g_tAnalogCalibrationData.usAD7606Millivolt_20mA[5] - (float)g_tAnalogCalibrationData.usAD7606Millivolt_4mA[5]));
	g_tAnalogCoefficientData.usAD7606Coefficient[6] = (float)(0 / ((float)g_tAnalogCalibrationData.usAD7606Millivolt_20mA[6] - (float)g_tAnalogCalibrationData.usAD7606Millivolt_4mA[6]));
	g_tAnalogCoefficientData.usAD7606Coefficient[7] = (float)(0 / ((float)g_tAnalogCalibrationData.usAD7606Millivolt_20mA[7] - (float)g_tAnalogCalibrationData.usAD7606Millivolt_4mA[7]));
#endif
}

/*
*********************************************************************************************************
*   函 数 名: gd_InitRobotHavCtrlValParameter
*   功能说明: 初始化机器人哈威控制值结构体变量
*   形    参: _pRobotHavCtrlVal：哈威控制值结构体
*   返 回 值: -1：失败
*              0：成功
*********************************************************************************************************
*/
int8_t gd_InitRobotHavCtrlValParameter(pRobotHavCtrlValue_T _pRobotHavCtrlVal)
{
	_pRobotHavCtrlVal->sLeftTrack = 0;
	_pRobotHavCtrlVal->sRightTrack = 0;
	_pRobotHavCtrlVal->sBaseRotation = 0;
	_pRobotHavCtrlVal->sTescArm = 0;
	_pRobotHavCtrlVal->sForeArm = 0;
	_pRobotHavCtrlVal->sBigArm = 0;
	_pRobotHavCtrlVal->sGripperRotation = 0;
	_pRobotHavCtrlVal->sOpenClose = 0;
	_pRobotHavCtrlVal->sBucket = 0;
	_pRobotHavCtrlVal->sOffset = 0;
	_pRobotHavCtrlVal->sBracket = 0;
	_pRobotHavCtrlVal->sLeftOutriggerH = 0;
	_pRobotHavCtrlVal->sLeftOutriggerV = 0;
	_pRobotHavCtrlVal->sRightOutriggerH = 0;
	_pRobotHavCtrlVal->sRightOutriggerV = 0;

#if 0 /* 测试是否复位成功 */
	log_info("%4d %4d %4d %4d %4d %4d %4d %4d %4d %4d %4d %4d %4d %4d %4d", _pRobotHavCtrlVal->sLeftTrack, _pRobotHavCtrlVal->sRightTrack,
	         _pRobotHavCtrlVal->sBaseRotation, _pRobotHavCtrlVal->sTescArm, _pRobotHavCtrlVal->sForeArm, _pRobotHavCtrlVal->sBigArm,
	         _pRobotHavCtrlVal->sGripperRotation, _pRobotHavCtrlVal->sOpenClose, _pRobotHavCtrlVal->sBucket, _pRobotHavCtrlVal->sOffset,
	         _pRobotHavCtrlVal->sBracket, _pRobotHavCtrlVal->sLeftOutriggerH, _pRobotHavCtrlVal->sLeftOutriggerV, _pRobotHavCtrlVal->sRightOutriggerH,
	         _pRobotHavCtrlVal->sRightOutriggerV);
#endif

	return 0;
}

/*
*********************************************************************************************************
*   函 数 名: gd_InitRobotAutoRunParameter
*   功能说明: 初始化机器人自动运行结构体参数
*   形    参: _pRobotAutoRunVal：自动运行结构体
*   返 回 值: -1：失败
*              0：成功
*********************************************************************************************************
*/
int8_t gd_InitRobotAutoRunParameter(pRobotAutoRunParameters_T _pRobotAutoRunVal)
{
	_pRobotAutoRunVal->ucTrackAutoIsRunning = _false_;

	_pRobotAutoRunVal->ucAutoFinishFlg = 0x00;
	_pRobotAutoRunVal->ucArmAutoIsRunning = _false_;
	_pRobotAutoRunVal->ucArmAutoRunIsTimeout = _false_;
	_pRobotAutoRunVal->ucAutoRunTimes = 0;

	_pRobotAutoRunVal->usBigArmTargetLocation = 0;
	_pRobotAutoRunVal->usBigArmDecLocation = 0;
	_pRobotAutoRunVal->usBigArmMaxCtrlVal = 0;
	_pRobotAutoRunVal->usBigArmMinCtrlVal = 0;

	_pRobotAutoRunVal->usForeArmTargetLocation = 0;
	_pRobotAutoRunVal->usForeArmDecLocation = 0;
	_pRobotAutoRunVal->usForeArmMaxCtrlVal = 0;
	_pRobotAutoRunVal->usForeArmMinCtrlVal = 0;

	_pRobotAutoRunVal->usTescArmTargetLocation = 0;
	_pRobotAutoRunVal->usTescArmDecLocation = 0;
	_pRobotAutoRunVal->usTescArmMaxCtrlVal = 0;
	_pRobotAutoRunVal->usTescArmMinCtrlVal = 0;

	_pRobotAutoRunVal->usBucketTargetLocation = 0;
	_pRobotAutoRunVal->usBucketDecLocation = 0;
	_pRobotAutoRunVal->usBucketMaxCtrlVal = 0;
	_pRobotAutoRunVal->usBucketMinCtrlVal = 0;

	_pRobotAutoRunVal->ucOpenCloseTargetLocation = 0;
	_pRobotAutoRunVal->ucOpenCloseDecLocation = 0;
	_pRobotAutoRunVal->usOpenCloseMaxCtrlVal = 0;
	_pRobotAutoRunVal->usOpenCloseMinCtrlVal = 0;

	_pRobotAutoRunVal->usForwardTargetLocation = 0;
	_pRobotAutoRunVal->usForwardDecLocation = 0;
	_pRobotAutoRunVal->usForwardMaxCtrlVal = 0;
	_pRobotAutoRunVal->usForwardMinCtrlVal = 0;

	_pRobotAutoRunVal->usBackTargetLocation = 0;
	_pRobotAutoRunVal->usBackDecLocation = 0;
	_pRobotAutoRunVal->usBackMaxCtrlVal = 0;
	_pRobotAutoRunVal->usBackMinCtrlVal = 0;

#if 0 /* 测试结构体数据是否复位成功，临时赋值 */
	_pRobotAutoRunVal->tRobotHavCtrlValue.sLeftTrack = 500;
	_pRobotAutoRunVal->tRobotHavCtrlValue.sRightTrack = 500;
	_pRobotAutoRunVal->tRobotHavCtrlValue.sBaseRotation = 500;
	_pRobotAutoRunVal->tRobotHavCtrlValue.sTescArm = 500;
	_pRobotAutoRunVal->tRobotHavCtrlValue.sForeArm = 500;
	_pRobotAutoRunVal->tRobotHavCtrlValue.sBigArm = 500;
	_pRobotAutoRunVal->tRobotHavCtrlValue.sGripperRotation = 500;
	_pRobotAutoRunVal->tRobotHavCtrlValue.sOpenClose = 500;
	_pRobotAutoRunVal->tRobotHavCtrlValue.sBucket = 500;
	_pRobotAutoRunVal->tRobotHavCtrlValue.sOffset = 500;
	_pRobotAutoRunVal->tRobotHavCtrlValue.sBracket = 500;
	_pRobotAutoRunVal->tRobotHavCtrlValue.sLeftOutriggerH = 500;
	_pRobotAutoRunVal->tRobotHavCtrlValue.sLeftOutriggerV = 500;
	_pRobotAutoRunVal->tRobotHavCtrlValue.sRightOutriggerH = 500;
	_pRobotAutoRunVal->tRobotHavCtrlValue.sRightOutriggerV = 500;

	log_info("%4d %4d %4d %4d %4d %4d %4d %4d %4d %4d %4d %4d %4d %4d %4d", _pRobotAutoRunVal->tRobotHavCtrlValue.sLeftTrack, _pRobotAutoRunVal->tRobotHavCtrlValue.sRightTrack,
	         _pRobotAutoRunVal->tRobotHavCtrlValue.sBaseRotation, _pRobotAutoRunVal->tRobotHavCtrlValue.sTescArm, _pRobotAutoRunVal->tRobotHavCtrlValue.sForeArm, _pRobotAutoRunVal->tRobotHavCtrlValue.sBigArm,
	         _pRobotAutoRunVal->tRobotHavCtrlValue.sGripperRotation, _pRobotAutoRunVal->tRobotHavCtrlValue.sOpenClose, _pRobotAutoRunVal->tRobotHavCtrlValue.sBucket, _pRobotAutoRunVal->tRobotHavCtrlValue.sOffset,
	         _pRobotAutoRunVal->tRobotHavCtrlValue.sBracket, _pRobotAutoRunVal->tRobotHavCtrlValue.sLeftOutriggerH, _pRobotAutoRunVal->tRobotHavCtrlValue.sLeftOutriggerV, _pRobotAutoRunVal->tRobotHavCtrlValue.sRightOutriggerH,
	         _pRobotAutoRunVal->tRobotHavCtrlValue.sRightOutriggerV);
#endif
	gd_InitRobotHavCtrlValParameter(&_pRobotAutoRunVal->tRobotHavCtrlValue);

	return 0;
}

/*
*********************************************************************************************************
*   函 数 名: AppTaskCreate
*   功能说明: 创建应用任务
*   形    参: 无
*   返 回 值: 无
*********************************************************************************************************
*/
static void AppTaskCreate(void)
{
	UINT ret_tx;

	ret_tx = tx_thread_create(&AppTaskEthRobotTCB,             /* 任务控制块地址 */
	                          "App EthRobot",                  /* 任务名 */
	                          AppTaskEthRobot,                 /* 启动任务函数地址 */
	                          0,                               /* 传递给任务的参数 */
	                          &AppTaskEthRobotStk[0],          /* 堆栈基地址 */
	                          APP_CFG_TASK_ETH_ROBOT_STK_SIZE, /* 堆栈空间大小 */
	                          APP_CFG_TASK_ETH_ROBOT_PRIO,     /* 任务优先级*/
	                          APP_CFG_TASK_ETH_ROBOT_PRIO,     /* 任务抢占阀值 */
	                          TX_NO_TIME_SLICE,                /* 不开启时间片 */
	                          TX_AUTO_START);                  /* 创建后立即启动 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> AppTaskEthRobot() Task Create Ok.", __func__);
	else
		log_error("%s --> AppTaskEthRobot() Task Create Error(0x%.2X).", __func__, ret_tx);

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

	ret_tx = tx_thread_create(&AppTaskPhyCheckTCB,             /* 任务控制块地址 */
	                          "App PhyCheck",                  /* 任务名 */
	                          AppTaskPhyCheck,                 /* 启动任务函数地址 */
	                          0,                               /* 传递给任务的参数 */
	                          &AppTaskPhyCheckStk[0],          /* 堆栈基地址 */
	                          APP_CFG_TASK_PHY_CHECK_STK_SIZE, /* 堆栈空间大小 */
	                          APP_CFG_TASK_PHY_CHECK_PRIO,     /* 任务优先级*/
	                          APP_CFG_TASK_PHY_CHECK_PRIO,     /* 任务抢占阀值 */
	                          TX_NO_TIME_SLICE,                /* 不开启时间片 */
	                          TX_AUTO_START);                  /* 创建后立即启动 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> AppTaskPhyCheck() Task Create Ok.", __func__);
	else
		log_error("%s --> AppTaskPhyCheck() Task Create Error(0x%.2X).", __func__, ret_tx);

	ret_tx = tx_thread_create(&AppTaskEthLinkTCB,             /* 任务控制块地址 */
	                          "App EthLink",                  /* 任务名 */
	                          AppTaskEthLink,                 /* 启动任务函数地址 */
	                          0,                               /* 传递给任务的参数 */
	                          &AppTaskEthLinkStk[0],          /* 堆栈基地址 */
	                          APP_CFG_TASK_ETH_LINK_STK_SIZE, /* 堆栈空间大小 */
	                          APP_CFG_TASK_ETH_LINK_PRIO,     /* 任务优先级*/
	                          APP_CFG_TASK_ETH_LINK_PRIO,     /* 任务抢占阀值 */
	                          TX_NO_TIME_SLICE,                /* 不开启时间片 */
	                          TX_DONT_START);                  /* 创建后立即启动 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> AppTaskEthLink() Task Create Ok.", __func__);
	else
		log_error("%s --> AppTaskEthLink() Task Create Error(0x%.2X).", __func__, ret_tx);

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

	ret_tx = tx_thread_create(&AppTaskActionControlTCB,             /* 任务控制块地址 */
	                          "App ActionControl",                  /* 任务名 */
	                          AppTaskActionControl,                 /* 启动任务函数地址 */
	                          0,                                    /* 传递给任务的参数 */
	                          &AppTaskActionControlStk[0],          /* 堆栈基地址 */
	                          APP_CFG_TASK_ACTION_CONTROL_STK_SIZE, /* 堆栈空间大小 */
	                          APP_CFG_TASK_ACTION_CONTROL_PRIO,     /* 任务优先级*/
	                          APP_CFG_TASK_ACTION_CONTROL_PRIO,     /* 任务抢占阀值 */
	                          TX_NO_TIME_SLICE,                     /* 不开启时间片 */
	                          TX_AUTO_START);                       /* 创建后立即启动 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> AppTaskActionControl() Task Create Ok.", __func__);
	else
		log_error("%s --> AppTaskActionControl() Task Create Error(0x%.2X).", __func__, ret_tx);

	ret_tx = tx_thread_create(&AppTaskSpaceArmControlTCB,              /* 任务控制块地址 */
	                          "App SpaceArmControl",                   /* 任务名 */
	                          AppTaskSpaceArmControl,                  /* 启动任务函数地址 */
	                          0,                                       /* 传递给任务的参数 */
	                          &AppTaskSpaceArmControlStk[0],           /* 堆栈基地址 */
	                          APP_CFG_TASK_SPACE_ARM_CONTROL_STK_SIZE, /* 堆栈空间大小 */
	                          APP_CFG_TASK_SPACE_ARM_CONTROL_PRIO,     /* 任务优先级*/
	                          APP_CFG_TASK_SPACE_ARM_CONTROL_PRIO,     /* 任务抢占阀值 */
	                          TX_NO_TIME_SLICE,                        /* 不开启时间片 */
	                          TX_AUTO_START);                          /* 创建后立即启动 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> AppTaskSpaceArmControl() Task Create Ok.", __func__);
	else
		log_error("%s --> AppTaskSpaceArmControl() Task Create Error(0x%.2X).", __func__, ret_tx);

	ret_tx = tx_thread_create(&AppTaskCanRecvTCB,             /* 任务控制块地址 */
	                          "App CanRecv",                  /* 任务名 */
	                          AppTaskCanRecv,                 /* 启动任务函数地址 */
	                          0,                              /* 传递给任务的参数 */
	                          &AppTaskCanRecvStk[0],          /* 堆栈基地址 */
	                          APP_CFG_TASK_CAN_RECV_STK_SIZE, /* 堆栈空间大小 */
	                          APP_CFG_TASK_CAN_RECV_PRIO,     /* 任务优先级*/
	                          APP_CFG_TASK_CAN_RECV_PRIO,     /* 任务抢占阀值 */
	                          TX_NO_TIME_SLICE,               /* 不开启时间片 */
	                          TX_AUTO_START);                 /* 创建后立即启动 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> AppTaskCanRecv() Task Create Ok.", __func__);
	else
		log_error("%s --> AppTaskCanRecv() Task Create Error(0x%.2X).", __func__, ret_tx);

	ret_tx = tx_thread_create(&AppTaskSensorMonitorTCB,             /* 任务控制块地址 */
	                          "App SensorMonitor",                  /* 任务名 */
	                          AppTaskSensorMonitor,                 /* 启动任务函数地址 */
	                          0,                                    /* 传递给任务的参数 */
	                          &AppTaskSensorMonitorStk[0],          /* 堆栈基地址 */
	                          APP_CFG_TASK_SENSOR_MONITOR_STK_SIZE, /* 堆栈空间大小 */
	                          APP_CFG_TASK_SENSOR_MONITOR_PRIO,     /* 任务优先级*/
	                          APP_CFG_TASK_SENSOR_MONITOR_PRIO,     /* 任务抢占阀值 */
	                          TX_NO_TIME_SLICE,                     /* 不开启时间片 */
	                          TX_AUTO_START);                       /* 创建后立即启动 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> AppTaskSensorMonitor() Task Create Ok.", __func__);
	else
		log_error("%s --> AppTaskSensorMonitor() Task Create Error(0x%.2X).", __func__, ret_tx);

	ret_tx = tx_thread_create(&AppTaskSendToXavierTCB,              /* 任务控制块地址 */
	                          "App SendToXavier",                   /* 任务名 */
	                          AppTaskSendToXavier,                  /* 启动任务函数地址 */
	                          0,                                    /* 传递给任务的参数 */
	                          &AppTaskSendToXavierStk[0],           /* 堆栈基地址 */
	                          APP_CFG_TASK_SEND_TO_XAVIER_STK_SIZE, /* 堆栈空间大小 */
	                          APP_CFG_TASK_SEND_TO_XAVIER_PRIO,     /* 任务优先级*/
	                          APP_CFG_TASK_SEND_TO_XAVIER_PRIO,     /* 任务抢占阀值 */
	                          TX_NO_TIME_SLICE,                     /* 不开启时间片 */
	                          TX_DONT_START);                       /* 创建后立即启动 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> AppTaskSendToXavier() Task Create Ok.", __func__);
	else
		log_error("%s --> AppTaskSendToXavier() Task Create Error(0x%.2X).", __func__, ret_tx);
}

/*
*********************************************************************************************************
*   函 数 名: AppObjCreate
*   功能说明: 创建任务通讯
*   形    参: 无
*   返 回 值: 无
*********************************************************************************************************
*/
static void AppObjCreate(void)
{
	uint32_t ret_tx;

	/* 创建互斥信号量 */
	tx_mutex_create(&AppPrintfSemp, "AppPrintfSemp", TX_NO_INHERIT);

	/* 创建信号量，初始值为 0，用于信号同步 */
	ret_tx = tx_semaphore_create(&Semaphore, "Semaphore", 0);
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> Semaphore Create Ok.", __func__);
	else
		log_error("%s --> Semaphore Create Error(0x%.2X).", __func__, ret_tx);

	/* 创建信号量，初始值为 0，用于信号同步 */
	ret_tx = tx_semaphore_create(&Sem_AutoFinish, "Semaphore", 0);
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> Sem_AutoFinish Create Ok.", __func__);
	else
		log_error("%s --> Sem_AutoFinish Create Error(0x%.2X).", __func__, ret_tx);

	/* 创建看门狗事件标志组 */
	ret_tx = tx_event_flags_create(&EventGroup_Iwdg, "EventGroupIwdg");
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> EventGroup_Iwdg Create Ok.", __func__);
	else
		log_error("%s --> EventGroup_Iwdg Create Error(0x%.2X).", __func__, ret_tx);

	ret_tx = tx_queue_create(&Queue_UsartReceive,
	                         /* 传值 */               "QueueUsartRecv",
	                         9,  /* 每次消息队列发送的数据大小，单位32bit，范围1-16，最大64字节 */
	                         (VOID *)Queue_UsartReceiveBuffer,
	                         9 * 4 * 20); /* 单位字节，表示可用于消息队列的总字节数，必须是4字节的倍数 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> Queue_UsartReceive Create Ok.", __func__);
	else
		log_error("%s --> Queue_UsartReceive Create Error(0x%.2X).", __func__, ret_tx);

	ret_tx = tx_queue_create(&QueueEthReceive,
	                         /* 传值 */               "QueueEthRobotRecv",
	                         16,  /* 每次消息队列发送的数据大小，单位32bit，范围1-16，最大64字节 */
	                         (VOID *)QueueEthReceiveBuffer,
	                         16 * 4 * 10); /* 单位字节，表示可用于消息队列的总字节数，必须是4字节的倍数 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> QueueEthReceive Create Ok.", __func__);
	else
		log_error("%s --> QueueEthReceive Create Error(0x%.2X).", __func__, ret_tx);

	ret_tx = tx_queue_create(&Queue_CanRecv,
	                         /* 传值 */               "QueueCanRecv",
	                         3,  /* 每次消息队列发送的数据大小，单位32bit，范围1-16，最大64字节 */
	                         (VOID *)Queue_CanRecvBuffer,
	                         3 * 4 * 10); /* 单位字节，表示可用于消息队列的总字节数，必须是4字节的倍数 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> Queue_CanRecv Create Ok.", __func__);
	else
		log_error("%s --> Queue_CanRecv Create Error(0x%.2X).", __func__, ret_tx);

	ret_tx = tx_queue_create(&Queue_ADS12561Receive,
	                         /* 传值 */               "Queue_ADS12561Receive",
	                         12,  /* 每次消息队列发送的数据大小 48字节，单位32bit，范围1-16，最大64字节 */
	                         (VOID *)Queue_ADS12561ReceiveBuffer,
	                         12 * 4 * 10); /* 单位字节，表示可用于消息队列的总字节数，必须是4字节的倍数 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> Queue_ADS12561Receive Create Ok.", __func__);
	else
		log_error("%s --> Queue_ADS12561Receive Create Error(0x%.2X).", __func__, ret_tx);

	ret_tx = tx_queue_create(&Queue_ADS12562Receive,
	                         /* 传值 */               "Queue_ADS12562Receive",
	                         12,  /* 每次消息队列发送的数据大小 48字节，单位32bit，范围1-16，最大64字节 */
	                         (VOID *)Queue_ADS12562ReceiveBuffer,
	                         12 * 4 * 10); /* 单位字节，表示可用于消息队列的总字节数，必须是4字节的倍数 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> Queue_ADS12562Receive Create Ok.", __func__);
	else
		log_error("%s --> Queue_ADS12562Receive Create Error(0x%.2X).", __func__, ret_tx);

	ret_tx = tx_queue_create(&Queue_ADS12563Receive,
	                         /* 传值 */               "Queue_ADS12563Receive",
	                         12,  /* 每次消息队列发送的数据大小 48字节，单位32bit，范围1-16，最大64字节 */
	                         (VOID *)Queue_ADS12563ReceiveBuffer,
	                         12 * 4 * 10); /* 单位字节，表示可用于消息队列的总字节数，必须是4字节的倍数 */
	if(ret_tx == TX_SUCCESS)
		log_info("%s --> Queue_ADS12563Receive Create Ok.", __func__);
	else
		log_error("%s --> Queue_ADS12563Receive Create Error(0x%.2X).", __func__, ret_tx);
}

/*
*********************************************************************************************************
*   函 数 名: App_Printf
*   功能说明: 线程安全的printf方式
*   形    参: 同printf的参数。
*             在C中，当无法列出传递函数的所有实参的类型和数目时,可以用省略号指定参数表
*   返 回 值: 无
*********************************************************************************************************
*/
void App_Printf(const char *fmt, ...)
{
	char  buf_str[1000 + 1]; /* 特别注意，如果printf的变量较多，注意此局部变量的大小是否够用 */
	va_list   v_args;


	va_start(v_args, fmt);
	(void)vsnprintf((char *)&buf_str[0],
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
*   函 数 名: DispTaskInfo
*   功能说明: 将ThreadX任务信息通过串口打印出来
*   形    参：无
*   返 回 值: 无
*********************************************************************************************************
*/
void DispTaskInfo(void)
{
	TX_THREAD *p_tcb;           /* 定义一个任务控制块指针 */

	p_tcb = &AppTaskStartTCB;

	/* 打印标题 */
	App_Printf("================================================================\r\n");
	App_Printf("版本日期     : %s %s\r\n", __DATE__, __TIME__);
	App_Printf("CPU利用率    : %.2f%%\r\n", OSCPUUsage);
	App_Printf("任务执行时间 : %.9fs\r\n", (double)_tx_execution_thread_time_total / SystemCoreClock);
	App_Printf("空闲执行时间 : %.9fs\r\n", (double)_tx_execution_idle_time_total / SystemCoreClock);
	App_Printf("中断执行时间 : %.9fs\r\n", (double)_tx_execution_isr_time_total / SystemCoreClock);
	App_Printf("系统执行时间 : %.9fs\r\n", (double)(_tx_execution_thread_time_total + \
	           _tx_execution_idle_time_total +  \
	           _tx_execution_isr_time_total) / SystemCoreClock);
	App_Printf("系统执行时间 : %.2fh\r\n", ((double)(_tx_execution_thread_time_total + \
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
