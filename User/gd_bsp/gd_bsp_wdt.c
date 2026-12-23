/*
*********************************************************************************************************
*
*   模块名称 : 外置WDT看门狗驱动模块
*   文件名称 : gd_bsp_wdt.c
*   版    本 : V1.0
*   说    明 : 驱动外置WDT看门狗.
*
*   修改记录 :
*       版本号  日期         作者       说明
*       V1.0    2021-08-04 gongdivip   正式发布
*       V1.1
*
*   Copyright (C), 2021-2030
*
*********************************************************************************************************
*/
#include "includes.h"
#include "gd_bsp_wdt.h"

/*
	使用硬件看门狗时的注意事项（已经过实际测试）：
	1、使用gd_wdt_config()函数配置引脚后，必须在任务内循环调用gd_wdt_toggle(0)函数，否则系统将会出发硬件复位
	2、如果需要临时停止硬件看门狗功能，可以使用HAL_GPIO_DeInit(WDT_CONTROL_PORT, WDT_CONTROL_PIN)函数配置引脚
	   这样即使不循环进行引脚翻转，也不会造成系统复位重启
	3、如果需要重新开启硬件看门狗，那么重新调用gd_wdt_config()函数配置一次即可
*/

/****************************************************************************
* 名    称：gd_wdt_hard_config
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：无
****************************************************************************/
static void gd_wdt_hard_config(void)
{
	/* 定义一个GPIO_InitTypeDef类型的结构体 */
	GPIO_InitTypeDef  GPIO_InitStruct;

	/* 开启 WDT_CONTROL 相关的GPIO外设时钟 */
	WDT_CONTROL_CLK_ENABLE();

	/* 选择要控制的GPIO引脚 */
	GPIO_InitStruct.Pin = WDT_CONTROL_PIN;
	/* 设置引脚的输出类型为推挽输出 */
	GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
	/* 设置引脚为上拉模式，默认关闭 */
	GPIO_InitStruct.Pull  = GPIO_PULLUP;
	/* 设置引脚速率为低速 */
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	/* 调用库函数，使用上面配置的GPIO_InitStructure初始化GPIO */
	HAL_GPIO_Init(WDT_CONTROL_PORT, &GPIO_InitStruct);
}

/****************************************************************************
* 名    称：gd_wdt_config
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：无
****************************************************************************/
void gd_wdt_config(void)
{
	gd_wdt_hard_config();

	gd_wdt_close(0);
}

/*
****************************************************************************
* 函 数 名： gd_wdt_open
* 功能说明： 设置wdt控制引脚为高电平
* 形    参： _wdt_conrtol
* 返 回 值： 无
****************************************************************************
*/
void gd_wdt_open(uint8_t _wdt_conrtol)
{
	switch(_wdt_conrtol)
	{
	case 0:
//		WDT_CONTROL_SET(WDT_HIG);
		WDT_SET_HIGH();
		break;
	case 1:
		break;
	case 2:
		break;
	case 3:
		break;
	case 4:
		break;
	default:
		break;
	}
}

/*
****************************************************************************
* 函 数 名： gd_wdt_close
* 功能说明： 设置wdt控制引脚为低电平
* 形    参： _wdt_conrtol
* 返 回 值： 无
****************************************************************************
*/
void gd_wdt_close(uint8_t _wdt_conrtol)
{
	switch(_wdt_conrtol)
	{
	case 0:
//		WDT_CONTROL_SET(WDT_LOW);
		WDT_SET_LOW();
		break;
	case 1:
		break;
	case 2:
		break;
	case 3:
		break;
	case 4:
		break;
	default:
		break;
	}
}

/*
****************************************************************************
* 函 数 名： gd_wdt_toggle
* 功能说明： 反转wdt控制引脚电平
* 形    参： _wdt_conrtol
* 返 回 值： 无
****************************************************************************
*/
void gd_wdt_toggle(uint8_t _wdt_conrtol)
{
	switch(_wdt_conrtol)
	{
	case 0:
		WDT_TOGGLE();
		break;
	case 1:
		break;
	case 2:
		break;
	case 3:
		break;
	case 4:
		break;
	default:
		break;
	}
}

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
