#include "includes.h"

//初始化电压源设定
void POWER_Init(void)
{
	UNI_GPIO_CLK_ENABLE();
	WIFI_GPIO_CLK_ENABLE();
	RTC_GPIO_CLK_ENABLE();
	
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	
	GPIO_InitStruct.Pin = UNI_PIN;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(UNI_PORT,&GPIO_InitStruct);
	
	GPIO_InitStruct.Pin = WIFI_PIN;
	HAL_GPIO_Init(WIFI_PORT,&GPIO_InitStruct);
	
	GPIO_InitStruct.Pin = RTC_PIN;
	HAL_GPIO_Init(RTC_PORT,&GPIO_InitStruct);
		
	//写低电平 -->  开启电压
	HAL_GPIO_WritePin(UNI_PORT,UNI_PIN,0);
	HAL_GPIO_WritePin(RTC_PORT,RTC_PIN,0);	
	HAL_GPIO_WritePin(WIFI_PORT,WIFI_PIN,0);
	
	
}
