/**
 * @file    bsp_power.h
 * @brief   
 * @author  残橘子
 */
#include "includes.h"

//初始化电压源设定：分路延时上电，避免多路电源同时上电浪涌拉垮 3V3
void POWER_Init(void)
{
	UNI_GPIO_CLK_ENABLE();
	WIFI_GPIO_CLK_ENABLE();
	RTC_GPIO_CLK_ENABLE();
	
	//写低电平 -->  开启电压
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

	/* 1) 先开小电流轨 RTC / WIFI，等待稳定（内核未启动，用 DWT 版 HAL_Delay） */
	GPIO_InitStruct.Pin = RTC_PIN;
	HAL_GPIO_Init(RTC_PORT, &GPIO_InitStruct);
	GPIO_InitStruct.Pin = WIFI_PIN;
	HAL_GPIO_Init(WIFI_PORT, &GPIO_InitStruct);
	/* 2) 再开大电流轨 UNI（SD 卡等），等待上电浪涌过去 */
	GPIO_InitStruct.Pin = UNI_PIN;
	HAL_GPIO_Init(UNI_PORT, &GPIO_InitStruct);
	HAL_GPIO_WritePin(RTC_PORT, RTC_PIN, 0);
	HAL_GPIO_WritePin(WIFI_PORT, WIFI_PIN, 0);
	HAL_GPIO_WritePin(UNI_PORT, UNI_PIN, 0);

}
