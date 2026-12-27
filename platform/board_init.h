/*
 * board_init.h —— STM32L431 GCC 平台适配层（FPU / DWT 时基 / HAL_Init）
 */
#ifndef __BOARD_INIT_H__
#define __BOARD_INIT_H__

#include "stm32l4xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif



/* 平台预初始化：FPU 使能 + DWT 计数器 + HAL_Init（时钟/电源/串口见 BSP/bsp_*.c） */
void System_Init(void);

/* 统一错误处理（与 HAL 弱回调约定一致） */
void Error_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* __BOARD_INIT_H__ */
