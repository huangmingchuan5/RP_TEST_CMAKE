#ifndef __GD_BSP_LED_H
#define __GD_BSP_LED_H

#include "stm32h7xx_hal.h"

/*****************************************************************************

                                 配置引脚宏定义

******************************************************************************/
#define LED_LOW              GPIO_PIN_RESET
#define LED_HIG              GPIO_PIN_SET

#define LED1_PIN                  GPIO_PIN_6
#define LED1_GPIO_PORT            GPIOG
#define LED1_GPIO_CLK_ENABLE()    __HAL_RCC_GPIOG_CLK_ENABLE()

#define LED1_TOGGLE()             HAL_GPIO_TogglePin(LED1_GPIO_PORT, LED1_PIN)        /* 反转 USER_LED 控制引脚状态 */
#define LED1_SET(senbit)          HAL_GPIO_WritePin(LED1_GPIO_PORT, LED1_PIN, senbit) /* 设置 USER_LED 控制引脚为高或低 */
#define LED1_READ                 HAL_GPIO_ReadPin(LED1_GPIO_PORT, LED1_PIN)          /* 读取 USER_LED 控制引脚状态 */

#define LED2_PIN                  GPIO_PIN_7
#define LED2_GPIO_PORT            GPIOG
#define LED2_GPIO_CLK_ENABLE()    __HAL_RCC_GPIOG_CLK_ENABLE()

#define LED2_TOGGLE()             HAL_GPIO_TogglePin(LED2_GPIO_PORT, LED2_PIN)        /* 反转 USER_LED 控制引脚状态 */
#define LED2_SET(senbit)          HAL_GPIO_WritePin(LED2_GPIO_PORT, LED2_PIN, senbit) /* 设置 USER_LED 控制引脚为高或低 */
#define LED2_READ                 HAL_GPIO_ReadPin(LED2_GPIO_PORT, LED2_PIN)          /* 读取 USER_LED 控制引脚状态 */

#define LED3_PIN                  GPIO_PIN_8
#define LED3_GPIO_PORT            GPIOG
#define LED3_GPIO_CLK_ENABLE()    __HAL_RCC_GPIOG_CLK_ENABLE()

#define LED3_TOGGLE()             HAL_GPIO_TogglePin(LED3_GPIO_PORT, LED3_PIN)        /* 反转 USER_LED 控制引脚状态 */
#define LED3_SET(senbit)          HAL_GPIO_WritePin(LED3_GPIO_PORT, LED3_PIN, senbit) /* 设置 USER_LED 控制引脚为高或低 */
#define LED3_READ                 HAL_GPIO_ReadPin(LED3_GPIO_PORT, LED3_PIN)          /* 读取 USER_LED 控制引脚状态 */

/*****************************************************************************

                                   其他宏定义

******************************************************************************/


/*****************************************************************************

                                 定义结构体类型

******************************************************************************/
typedef enum
{
	LED1 = 0, /* LED1 — STATUS */
	LED2,     /* LED2 — ERROR */
	LED3,     /* LED3 — WARN */
	LEDN      /* LEDN — NONE */
} LED_E;

typedef enum
{
	LED_0 = 0,
	LED_1,
	LED_2,
	LED_MAX_NUM /* 勿删除，用来统计LED的数目 */
} LED_TYPE_E;

/*****************************************************************************

                                  内部配置函数

******************************************************************************/
static void gd_InitLedHard(void);

/*****************************************************************************

                                  外部调用函数

******************************************************************************/
void gd_InitLed(void);
void gd_LedToggle(LED_E _led);
void gd_LedOpen(LED_E _led);
void gd_LedClose(LED_E _led);

#endif /* __GD_BSP_LED_H */

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
