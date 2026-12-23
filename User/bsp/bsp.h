/*
*********************************************************************************************************
*
*	模块名称 : BSP模块(For STM32H7)
*	文件名称 : bsp.h
*	版    本 : V1.0
*	说    明 : 这是硬件底层驱动程序的主文件。每个c文件可以 #include "bsp.h" 来包含所有的外设驱动模块。
*			   bsp = Borad surport packet 板级支持包
*	修改记录 :
*		版本号  日期         作者       说明
*		V1.0    2021-8-2   gongdivip   正式发布
*
*	Copyright (C), 2021-2030
*
*********************************************************************************************************
*/

#ifndef _BSP_H_
#define _BSP_H_

#define STM32_V7    


/* 检查是否定义了开发板型号 */
#if !defined (STM32_V7)
	#error "Please define the board model : STM32_V7"
#endif

/* 定义 BSP 版本号 */
#define __STM32H7_BSP_VERSION		"1.1"

#define USE_THREADX    1

/* CPU空闲时执行的函数 */
//#define CPU_IDLE()		bsp_Idle()

/* 开关全局中断的宏 */
#define ENABLE_INT()	__set_PRIMASK(0)	/* 使能全局中断 */
#define DISABLE_INT()	__set_PRIMASK(1)	/* 禁止全局中断 */

/* 这个宏仅用于调试阶段排错 */
#define BSP_Printf		printf
//#define BSP_Printf(...)

#define EXTI9_5_ISR_MOVE_OUT		/* bsp.h 中定义此行，表示本函数移到 stam32f4xx_it.c。 避免重复定义 */

#define ERROR_HANDLER()		Error_Handler(__FILE__, __LINE__);

/* 默认是关闭状态 */
#define  Enable_EventRecorder  0

#if Enable_EventRecorder == 1
	#include "EventRecorder.h"
#endif

#include "stm32h7xx_hal.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stdbool.h>
#include <time.h>

#ifndef TRUE
	#define TRUE  1
#endif

#ifndef FALSE
	#define FALSE 0
#endif

/* 定义优先级分组 */
#define NVIC_PREEMPT_PRIORITY	4

/* GD-APP */
#include "app_diagnostic.h"
#include "gd_app_netxduo.h"
#include "gd_app_sd.h"
#include "gd_app_eeprom.h"
#include "gd_app_general_function.h"
#include "gd_app_pad.h"
#include "gd_app_gpu.h"
#include "gd_app_hawe.h"

/* GD-BSP */
#include "gd_bsp_usart.h"
#include "gd_bsp_iwdg.h"
#include "gd_bsp_wdt.h"
#include "gd_bsp_led.h"
#include "gd_bsp_di.h"
//#include "gd_bsp_do.h"
//#include "gd_bsp_fmc.h"
//#include "gd_bsp_ad7768.h"
//#include "gd_bsp_exti.h"
//#include "novalink.h"

#include "gd_bsp_can.h"
//#include "gd_bsp_max31865.h"
#include "gd_bsp_ds3231.h"
#include "gd_bsp_i2c_gpio.h"
#include "gd_bsp_i2c_24xx.h"
#include "gd_bsp_tmp112.h"
//#include "gd_bsp_fmcdma_ad7606.h"
//#include "gd_bsp_wifi_esp32s3.h"


/* Armfly */
#include "bsp_timer.h"
#include "bsp_dwt.h"
#include "bsp_tim_pwm.h"
#include "bsp_sdio_sd.h"

/* ThirdPartComponent */
#include "log.h"
#include "cot_led.h"
#include "cJSON.h"

/* 提供给其他C文件调用的函数 */
void gd_bsp_Init(void);
void bsp_Idle(void);
void System_Init(void);

void bsp_GetCpuID(uint32_t *_id);
void Error_Handler(char *file, uint32_t line);

#endif

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
