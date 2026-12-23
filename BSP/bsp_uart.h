#ifndef __BSP_UART_H
#define __BSP_UART_H
#include "stm32l4xx_hal.h"
/* 调试串口 USART1：PA9(TX) / PA10(RX) */
#define DEBUG_UART_BAUDRATE         115200U

void DebugUart_Init(uint32_t baudrate);

extern UART_HandleTypeDef debug_uart_handle;

#endif /* bsp_uart.h */