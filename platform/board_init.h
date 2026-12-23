/*
 * board_init.h —— STM32L431 板级基础初始化（时钟 80MHz / 电源域 GPIO / 调试串口）
 */
#ifndef __BOARD_INIT_H__
#define __BOARD_INIT_H__

#include "stm32l4xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 调试串口 USART1：PA9(TX) / PA10(RX) */
#define DEBUG_UART_BAUDRATE     115200U

/* 系统基础初始化：HAL_Init -> 时钟 MSI+PLL 80MHz -> 3V3 电源开关 GPIO -> 调试串口 */
void System_Init(void);

/* 统一错误处理（与 HAL 弱回调约定一致） */
void Error_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* __BOARD_INIT_H__ */
