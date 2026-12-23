#ifndef __GD_BSP_DO_H
#define __GD_BSP_DO_H

#include "includes.h"

typedef enum
{
	DO1 = 0,
	DO2,
	DO3,
	DO4,
	DO_SUM
} do_number;

/*****************************************************************************

                                 配置引脚宏定义

******************************************************************************/
#define DO_HIG                          GPIO_PIN_SET
#define DO_LOW              	        GPIO_PIN_RESET

#define DO1_PIN                         GPIO_PIN_4
#define DO1_GPIO_PORT                   GPIOJ
#define DO1_GPIO_CLK_ENABLE()           __HAL_RCC_GPIOJ_CLK_ENABLE()

#define DO2_PIN                         GPIO_PIN_1
#define DO2_GPIO_PORT                   GPIOG
#define DO2_GPIO_CLK_ENABLE()           __HAL_RCC_GPIOG_CLK_ENABLE()

#define DO3_PIN                         GPIO_PIN_2
#define DO3_GPIO_PORT                   GPIOJ
#define DO3_GPIO_CLK_ENABLE()           __HAL_RCC_GPIOJ_CLK_ENABLE()

#define DO4_PIN                         GPIO_PIN_3
#define DO4_GPIO_PORT                   GPIOJ
#define DO4_GPIO_CLK_ENABLE()           __HAL_RCC_GPIOJ_CLK_ENABLE()

#define DO1_TOGGLE()    		   	    HAL_GPIO_TogglePin(DO1_GPIO_PORT, DO1_PIN)        /* 反转 DO1 控制引脚状态 */
#define DO1_SET(senbit)                 HAL_GPIO_WritePin(DO1_GPIO_PORT, DO1_PIN, senbit) /* 设置 DO1 控制引脚为高或低 */
#define DO1_READ                        HAL_GPIO_ReadPin(DO1_GPIO_PORT, DO1_PIN)          /* 读取 DO1 控制引脚状态 */

#define DO2_TOGGLE()    		   	    HAL_GPIO_TogglePin(DO2_GPIO_PORT, DO2_PIN)        /* 反转 DO2 控制引脚状态 */
#define DO2_SET(senbit)                 HAL_GPIO_WritePin(DO2_GPIO_PORT, DO2_PIN, senbit) /* 设置 DO2 控制引脚为高或低 */
#define DO2_READ                        HAL_GPIO_ReadPin(DO2_GPIO_PORT, DO2_PIN)          /* 读取 DO2 控制引脚状态 */

#define DO3_TOGGLE()    		   	    HAL_GPIO_TogglePin(DO3_GPIO_PORT, DO3_PIN)        /* 反转 DO3 控制引脚状态 */
#define DO3_SET(senbit)                 HAL_GPIO_WritePin(DO3_GPIO_PORT, DO3_PIN, senbit) /* 设置 DO3 控制引脚为高或低 */
#define DO3_READ                        HAL_GPIO_ReadPin(DO3_GPIO_PORT, DO3_PIN)          /* 读取 DO3 控制引脚状态 */

#define DO4_TOGGLE()    		   	    HAL_GPIO_TogglePin(DO4_GPIO_PORT, DO4_PIN)        /* 反转 DO4 控制引脚状态 */
#define DO4_SET(senbit)                 HAL_GPIO_WritePin(DO4_GPIO_PORT, DO4_PIN, senbit) /* 设置 DO4 控制引脚为高或低 */
#define DO4_READ                        HAL_GPIO_ReadPin(DO4_GPIO_PORT, DO4_PIN)          /* 读取 DO4 控制引脚状态 */

/*****************************************************************************

                                  内部配置函数

******************************************************************************/
static void gd_InitDoHard(void);

/*****************************************************************************

                                  外部调用函数

******************************************************************************/
void gd_InitDo(void);

#endif /* __GD_BSP_DO_H */

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
