#ifndef __BSP_EXTI_H
#define	__BSP_EXTI_H

#include "bsp.h"

//引脚定义
/*******************************************************/
#define SampleTrg_INT_GPIO_PORT                GPIOF
#define SampleTrg_INT_GPIO_CLK_ENABLE()        __GPIOF_CLK_ENABLE()
#define SampleTrg_INT_GPIO_PIN                 GPIO_PIN_2
#define SampleTrg_INT_EXTI_IRQ                 EXTI2_IRQn
#define SampleTrg_IRQHandler                   EXTI2_IRQHandler


/*******************************************************/

void EXTI_SampleTrg_Config(void);

#endif /* __EXTI_H */




