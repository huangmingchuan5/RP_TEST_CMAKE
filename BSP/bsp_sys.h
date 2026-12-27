#ifndef __BSP_SYS_H
#define __BSP_SYS_H

#include "stm32l4xx_hal.h"

/* 配置系统时钟：MSI(4MHz) -> PLL -> SYSCLK/HCLK/PCLK1/PCLK2 = 80MHz */
HAL_StatusTypeDef SystemClock_Config(void);

#endif /* __BSP_SYS_H */
