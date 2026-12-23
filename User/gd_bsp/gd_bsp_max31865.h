#ifndef __GD_BSP_MAX31865_H
#define __GD_BSP_MAX31865_H

#include "stm32h7xx_hal.h"

#define RREF  400 /* 430Ω */

/*****************************************************************************

                                 配置引脚宏定义

******************************************************************************/
#define MAX31865_LOW                      GPIO_PIN_RESET
#define MAX31865_HIG                      GPIO_PIN_SET

#define ADG708_LOW                        GPIO_PIN_RESET
#define ADG708_HIG                        GPIO_PIN_SET

#define MAX31865_NSS_PIN                  GPIO_PIN_4
#define MAX31865_NSS_GPIO_PORT            GPIOE
#define MAX31865_NSS_SET(senbit)          HAL_GPIO_WritePin(MAX31865_NSS_GPIO_PORT, MAX31865_NSS_PIN, senbit) 

#define ADG708_A0                         GPIO_PIN_4
#define ADG708_A0_GPIO_PORT               GPIOI
#define ADG708_A0_SET(senbit)              HAL_GPIO_WritePin(ADG708_A0_GPIO_PORT, ADG708_A0, senbit) 

#define ADG708_A1                         GPIO_PIN_5
#define ADG708_A1_GPIO_PORT               GPIOI
#define ADG708_A1_SET(senbit)             HAL_GPIO_WritePin(ADG708_A1_GPIO_PORT, ADG708_A1, senbit) 

#define ADG708_A2                         GPIO_PIN_6
#define ADG708_A2_GPIO_PORT               GPIOI
#define ADG708_A2_SET(senbit)             HAL_GPIO_WritePin(ADG708_A2_GPIO_PORT, ADG708_A2, senbit) 

extern SPI_HandleTypeDef hspi4;

/*****************************************************************************

                                   其他宏定义

******************************************************************************/


/*****************************************************************************

                                 定义结构体类型

******************************************************************************/


/*****************************************************************************

                                  内部配置函数

******************************************************************************/
static void gd_InitMAX31865Hard(void);
static uint8_t MAX31865_SB_Read(uint8_t addr);
static void MAX31865_SB_Write(uint8_t addr, uint8_t wdata);

/*****************************************************************************

                                  外部调用函数

******************************************************************************/
void gd_InitMAX31865(void);
void gd_ChannelSelectADG708(uint8_t _ucChannel);
float gd_MAX31865GetTempture(void);

#endif /* __GD_BSP_MAX31865_H */

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
