/*
*********************************************************************************************************
*
*   模块名称 : DO驱动模块
*   文件名称 : gd_bsp_do.c
*   版    本 : V1.1
*   说    明 : 驱动DO输出.
*
*   修改记录 :
*       版本号  日期           作者        说明
*       V1.0    2021-07-28   gongdivip   正式发布
*       V1.1    2022-10-24   gongdivip   正式发布
*
*   Copyright (C), 2021-2030
*
*********************************************************************************************************
*/
#include "includes.h"
#include "gd_bsp_do.h"

/****************************************************************************
* 名    称：gd_InitDoHard
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：无
****************************************************************************/
static void gd_InitDoHard(void)
{
	/* 定义一个GPIO_InitTypeDef类型的结构体 */
	GPIO_InitTypeDef  GPIO_InitStruct;

	/* 开启 全部 DO 相关的GPIO外设时钟 */
	DO1_GPIO_CLK_ENABLE();
	DO2_GPIO_CLK_ENABLE();
	DO3_GPIO_CLK_ENABLE();
	DO4_GPIO_CLK_ENABLE();

	/* 设置引脚的输出类型为推挽输出 */
	GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
	/* 设置引脚为上拉模式，默认关闭 */
	GPIO_InitStruct.Pull  = GPIO_PULLUP;
	/* 设置引脚速率为低速 */
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	/* 选择要控制的GPIO引脚 */
	GPIO_InitStruct.Pin = DO1_PIN;
	/* 调用库函数，使用上面配置的GPIO_InitStructure初始化GPIO */
	HAL_GPIO_Init(DO1_GPIO_PORT, &GPIO_InitStruct);

	GPIO_InitStruct.Pin = DO2_PIN;
	HAL_GPIO_Init(DO2_GPIO_PORT, &GPIO_InitStruct);

	GPIO_InitStruct.Pin = DO3_PIN;
	HAL_GPIO_Init(DO3_GPIO_PORT, &GPIO_InitStruct);

	GPIO_InitStruct.Pin = DO4_PIN;
	HAL_GPIO_Init(DO4_GPIO_PORT, &GPIO_InitStruct);
}

/****************************************************************************
* 名    称：gd_InitDo
* 功    能：初始化DO
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：无
****************************************************************************/
void gd_InitDo(void)
{
	gd_InitDoHard();
}

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
