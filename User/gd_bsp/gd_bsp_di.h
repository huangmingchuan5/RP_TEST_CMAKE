#ifndef __GD_BSP_DI_H
#define __GD_BSP_DI_H

#include "stm32h7xx_hal.h"

typedef enum
{
	DI1 = 0,
	DI2,
	DI3,
	DI4,
	DI_SUM
} di_number;

/*****************************************************************************

                                 配置引脚宏定义

******************************************************************************/
#define DI_HIG                          GPIO_PIN_SET
#define DI_LOW              	        GPIO_PIN_RESET

#define DI1_PIN                         GPIO_PIN_2
#define DI1_GPIO_PORT                   GPIOF
#define DI1_GPIO_CLK_ENABLE()           __HAL_RCC_GPIOF_CLK_ENABLE()

#define DI2_PIN                         GPIO_PIN_3
#define DI2_GPIO_PORT                   GPIOF
#define DI2_GPIO_CLK_ENABLE()           __HAL_RCC_GPIOF_CLK_ENABLE()

#define DI3_PIN                         GPIO_PIN_4
#define DI3_GPIO_PORT                   GPIOF
#define DI3_GPIO_CLK_ENABLE()           __HAL_RCC_GPIOF_CLK_ENABLE()

#define DI4_PIN                         GPIO_PIN_5
#define DI4_GPIO_PORT                   GPIOF
#define DI4_GPIO_CLK_ENABLE()           __HAL_RCC_GPIOF_CLK_ENABLE()

#define DI1_TOGGLE()    		   	     HAL_GPIO_TogglePin(DI1_GPIO_PORT, DI1_PIN)        /* 反转 DI1 控制引脚状态 */
#define DI1_SET(senbit)                  HAL_GPIO_WritePin(DI1_GPIO_PORT, DI1_PIN, senbit) /* 设置 DI1 控制引脚为高或低 */
#define DI1_READ                         HAL_GPIO_ReadPin(DI1_GPIO_PORT, DI1_PIN)          /* 读取 DI1 控制引脚状态 */

#define DI2_TOGGLE()    		   	     HAL_GPIO_TogglePin(DI2_GPIO_PORT, DI2_PIN)        /* 反转 DI2 控制引脚状态 */
#define DI2_SET(senbit)                  HAL_GPIO_WritePin(DI2_GPIO_PORT, DI2_PIN, senbit) /* 设置 DI2 控制引脚为高或低 */
#define DI2_READ                         HAL_GPIO_ReadPin(DI2_GPIO_PORT, DI2_PIN)          /* 读取 DI2 控制引脚状态 */

#define DI3_TOGGLE()    		   	     HAL_GPIO_TogglePin(DI3_GPIO_PORT, DI3_PIN)        /* 反转 DI3 控制引脚状态 */
#define DI3_SET(senbit)                  HAL_GPIO_WritePin(DI3_GPIO_PORT, DI3_PIN, senbit) /* 设置 DI3 控制引脚为高或低 */
#define DI3_READ                         HAL_GPIO_ReadPin(DI3_GPIO_PORT, DI3_PIN)          /* 读取 DI3 控制引脚状态 */

#define DI4_TOGGLE()    		   	     HAL_GPIO_TogglePin(DI4_GPIO_PORT, DI4_PIN)        /* 反转 DI4 控制引脚状态 */
#define DI4_SET(senbit)                  HAL_GPIO_WritePin(DI4_GPIO_PORT, DI4_PIN, senbit) /* 设置 DI4 控制引脚为高或低 */
#define DI4_READ                         HAL_GPIO_ReadPin(DI4_GPIO_PORT, DI4_PIN)          /* 读取 DI4 控制引脚状态 */

/*****************************************************************************

                                  内部配置函数

******************************************************************************/
static void gd_InitDiHard(void);

/*****************************************************************************

                                  外部调用函数

******************************************************************************/
void gd_InitDi(void);

#endif /* __GD_BSP_DI_H */

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
