/*
 * board_init.h —— 板级基础初始化（MPU / Cache / 时钟 400MHz / DWT 延时 / 调试串口）
 */
#ifndef __BOARD_INIT_H__
#define __BOARD_INIT_H__

#include "stm32h7xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 调试串口 USART1：PA9(TX) / PA10(RX)，与原理图/原工程一致 */
#define DEBUG_UART_BAUDRATE     115200U

/* 系统基础初始化：MPU -> Cache -> HAL_Init -> 时钟 400MHz -> DWT -> 调试串口 */
void System_Init(void);

/* DWT 周期计数器延时（不依赖 SysTick / RTOS） */
void bsp_DelayUS(uint32_t us);
void bsp_DelayMS(uint32_t ms);

/* 统一错误处理（原工程 bsp.c 中同名同签名） */
void Error_Handler(char *file, uint32_t line);

#ifdef __cplusplus
}
#endif

#endif /* __BOARD_INIT_H__ */
