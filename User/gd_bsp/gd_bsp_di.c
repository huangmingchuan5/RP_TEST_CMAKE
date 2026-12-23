/*
*********************************************************************************************************
*
*   模块名称 : DI驱动模块
*   文件名称 : gd_bsp_di.c
*   版    本 : V1.1
*   说    明 : 驱动DI输入.
*
*   修改记录 :
*       版本号  日期           作者        说明
*       V1.0    2021-07-28   gongdivip   正式发布
*       V1.1    2022-11-10   gongdivip   正式发布
*
*   Copyright (C), 2021-2030
*
*********************************************************************************************************
*/
#include "includes.h"
#include "gd_bsp_di.h"

/****************************************************************************
* 名    称：gd_InitDiHard
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：无
****************************************************************************/
static void gd_InitDiHard(void)
{
	/* 定义一个GPIO_InitTypeDef类型的结构体 */
	GPIO_InitTypeDef  GPIO_InitStruct;

	/* 开启 全部 DI 相关的GPIO外设时钟 */
	DI1_GPIO_CLK_ENABLE();
	DI2_GPIO_CLK_ENABLE();
	DI3_GPIO_CLK_ENABLE();
	DI4_GPIO_CLK_ENABLE();

	/* 设置引脚的输出类型，默认输入模式 */
	GPIO_InitStruct.Mode  = GPIO_MODE_INPUT;
	/* 设置引脚为上拉模式，默认上下拉不使能 */
	GPIO_InitStruct.Pull  = GPIO_NOPULL;
	/* 设置引脚速率为低速 */
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
	/* 选择要控制的GPIO引脚 */
	GPIO_InitStruct.Pin = DI1_PIN;
	/* 调用库函数，使用上面配置的GPIO_InitStructure初始化GPIO */
	HAL_GPIO_Init(DI1_GPIO_PORT, &GPIO_InitStruct);

	GPIO_InitStruct.Pin = DI2_PIN;
	HAL_GPIO_Init(DI2_GPIO_PORT, &GPIO_InitStruct);

	GPIO_InitStruct.Pin = DI3_PIN;
	HAL_GPIO_Init(DI3_GPIO_PORT, &GPIO_InitStruct);

	GPIO_InitStruct.Pin = DI4_PIN;
	HAL_GPIO_Init(DI4_GPIO_PORT, &GPIO_InitStruct);
}

/****************************************************************************
* 名    称：gd_InitDi
* 功    能：初始化DI
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：无
****************************************************************************/
void gd_InitDi(void)
{
	gd_InitDiHard();
}

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
