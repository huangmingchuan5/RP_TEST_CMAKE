/**
 * @file    bsp_power.h
 * @brief   
 * @author  残橘子
 */

#ifndef __POWER_H
#define __POWER_H

#include "stm32l4xx_hal.h"

#define UNI_PORT					GPIOB
#define UNI_PIN						GPIO_PIN_2
#define UNI_GPIO_CLK_ENABLE()		__HAL_RCC_GPIOB_CLK_ENABLE()

#define RTC_PORT					GPIOE
#define RTC_PIN						GPIO_PIN_7
#define RTC_GPIO_CLK_ENABLE()		__HAL_RCC_GPIOE_CLK_ENABLE()

#define WIFI_PORT					GPIOE
#define WIFI_PIN					GPIO_PIN_8
#define WIFI_GPIO_CLK_ENABLE()		__HAL_RCC_GPIOE_CLK_ENABLE()

void POWER_Init(void);

#endif
