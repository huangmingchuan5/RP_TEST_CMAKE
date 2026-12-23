/*
*********************************************************************************************************
*
*   模块名称 : LED灯驱动模块
*   文件名称 : gd_bsp_led.c
*   版    本 : V1.0
*   说    明 : 驱动LED.
*
*   修改记录 :
*       版本号  日期         作者       说明
*       V1.0    2021-07-28 gongdivip   正式发布
*       V1.1
*
*   Copyright (C), 2021-2030
*
*********************************************************************************************************
*/
#include "includes.h"
#include "gd_bsp_led.h"

/****************************************************************************
* 名    称：gd_InitLedHard
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：无
****************************************************************************/
static void gd_InitLedHard(void)
{
	/* 定义一个GPIO_InitTypeDef类型的结构体 */
	GPIO_InitTypeDef  GPIO_InitStruct;

	/* 开启 USER_LED 相关的GPIO外设时钟 */
	LED1_GPIO_CLK_ENABLE();

	/* 选择要控制的GPIO引脚 */
	GPIO_InitStruct.Pin = LED1_PIN | LED2_PIN | LED3_PIN;
	/* 设置引脚的输出类型为推挽输出 */
	GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
	/* 设置引脚为上拉模式，默认关闭 */
	GPIO_InitStruct.Pull  = GPIO_PULLUP;
	/* 设置引脚速率为低速 */
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	/* 调用库函数，使用上面配置的GPIO_InitStructure初始化GPIO */
	HAL_GPIO_Init(LED1_GPIO_PORT, &GPIO_InitStruct);

	LED1_SET(LED_HIG);
	LED2_SET(LED_HIG);
	LED3_SET(LED_HIG);
}

void CtrlLed1(cotLedState_e state)
{
	state == COT_LED_ON ? LED1_SET(LED_LOW) : LED1_SET(LED_HIG);
}

void CtrlLed2(cotLedState_e state)
{
	state == COT_LED_ON ? LED2_SET(LED_LOW) : LED2_SET(LED_HIG);
}

void CtrlLed3(cotLedState_e state)
{
	state == COT_LED_ON ? LED3_SET(LED_LOW) : LED3_SET(LED_HIG);
}

/****************************************************************************
* 名    称：gd_InitLed
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：无
****************************************************************************/
void gd_InitLed(void)
{
	static cotLedCfg_t s_ledTable[LED_MAX_NUM] =
	{
		{.pfnLedCtrl = CtrlLed1},
		{.pfnLedCtrl = CtrlLed2},
		{.pfnLedCtrl = CtrlLed3},
	};

	gd_InitLedHard();

	cotLed_Init(s_ledTable, LED_MAX_NUM);
}

/*
****************************************************************************
* 函 数 名： gd_LedOpen
* 功能说明： 开启 LED 灯
* 形    参： _eLed
* 返 回 值： 无
****************************************************************************
*/
void gd_LedOpen(LED_E _eLed)
{
	switch(_eLed)
	{
	case LEDN:
		LED1_SET(LED_LOW);
		LED2_SET(LED_LOW);
		LED3_SET(LED_LOW);
		break;
	case LED1:
		LED1_SET(LED_LOW);
		break;
	case LED2:
		LED2_SET(LED_LOW);
		break;
	case LED3:
		LED3_SET(LED_LOW);
		break;
	default:
		break;
	}
}

/*
****************************************************************************
* 函 数 名： gd_LedClose
* 功能说明： 关闭 LED 灯
* 形    参： _eLed
* 返 回 值： 无
****************************************************************************
*/
void gd_LedClose(LED_E _eLed)
{
	switch(_eLed)
	{
	case LEDN:
		LED1_SET(LED_HIG);
		LED2_SET(LED_HIG);
		LED3_SET(LED_HIG);
		break;
	case LED1:
		LED1_SET(LED_HIG);
		break;
	case LED2:
		LED2_SET(LED_HIG);
		break;
	case LED3:
		LED3_SET(LED_HIG);
		break;
	default:
		break;
	}
}

/*
****************************************************************************
* 函 数 名： gd_LedToggle
* 功能说明： 反转 LED 灯
* 形    参： _eLed
* 返 回 值： 无
****************************************************************************
*/
void gd_LedToggle(LED_E _eLed)
{
	switch(_eLed)
	{
	case LEDN:
		LED1_TOGGLE();
		LED2_TOGGLE();
		LED3_TOGGLE();
		break;
	case LED1:
		LED1_TOGGLE();
		break;
	case LED2:
		LED2_TOGGLE();
		break;
	case LED3:
		LED3_TOGGLE();
		break;
	default:
		break;
	}
}

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
