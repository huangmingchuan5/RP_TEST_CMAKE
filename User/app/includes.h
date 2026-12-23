/*
*********************************************************************************************************
*
*	模块名称 : 头文件汇总
*	文件名称 : includes.h
*	版    本 : V1.0
*	说    明 : 当前使用头文件汇总
*
*	修改记录 :
*		版本号    日期        作者        说明
*		V1.0    2021-08-02  gongdivip   首次发布
*
*	Copyright (C), 2021-2030
*
*********************************************************************************************************
*/

#ifndef  __INCLUDES_H__
#define  __INCLUDES_H__

/*
*********************************************************************************************************
*                                         标准库
*********************************************************************************************************
*/
#include  <stdarg.h>
#include  <stdio.h>
#include  <stdlib.h>
#include  <math.h>

/*
*********************************************************************************************************
*                                           OS
*********************************************************************************************************
*/
#include "tx_api.h"
#include "tx_timer.h"
#include "tx_execution_profile.h"
#include "nx_api.h"

/*
*********************************************************************************************************
*                                        APP / BSP
*********************************************************************************************************
*/
#include  <bsp.h>
#include "dm9162.h"

/*
*********************************************************************************************************
*                                           宏定义
*********************************************************************************************************
*/
#define bsp_ProPer1ms  SysTick_ISR

/*
*********************************************************************************************************
*                                          变量和函数
*********************************************************************************************************
*/
/* 方便RTOS里面使用 */
extern void SysTick_ISR(void);
extern void DispTaskInfo(void);
extern void App_Printf(const char *fmt, ...);

/* 任务时间统计使用 */
extern EXECUTION_TIME _tx_execution_thread_time_total;
extern EXECUTION_TIME _tx_execution_isr_time_total;
extern EXECUTION_TIME _tx_execution_idle_time_total;

extern TX_QUEUE Queue_UsartReceive; /* 串口数据接收队列 */
extern TX_QUEUE Queue_CanRecv;      /* CAN数据接收队列 */
extern TX_QUEUE QueueEthReceive;    /* 以太网数据接收队列 */

extern TX_QUEUE Queue_ADS12561Receive; /* ADC1模块数据接收队列 */
extern TX_QUEUE Queue_ADS12562Receive; /* ADC2模块数据接收队列 */
extern TX_QUEUE Queue_ADS12563Receive; /* ADC3模块数据接收队列 */

extern TX_EVENT_FLAGS_GROUP EventGroup_Iwdg;
extern TX_SEMAPHORE Semaphore;
extern TX_SEMAPHORE Sem_AutoFinish;

extern int8_t gd_InitRobotHavCtrlValParameter(pRobotHavCtrlValue_T _pRobotHavCtrlVal);
extern int8_t gd_InitRobotAutoRunParameter(pRobotAutoRunParameters_T _pRobotAutoRunVal);	

#endif

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
