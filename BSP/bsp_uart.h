#ifndef __BSP_UART_H
#define __BSP_UART_H

#include "stm32l4xx_hal.h"

/* 调试串口 USART1：PA9(TX) / PA10(RX)，AF7，115200-8-N-1 */
#define DEBUG_UART                  USART1
#define DEBUG_UART_BAUDRATE         115200u
#define DEBUG_UART_GPIO_PORT        GPIOA
#define DEBUG_UART_TX_PIN           GPIO_PIN_9
#define DEBUG_UART_RX_PIN           GPIO_PIN_10
#define DEBUG_UART_GPIO_AF          GPIO_AF7_USART1
#define DEBUG_UART_CLK_ENABLE()     __HAL_RCC_USART1_CLK_ENABLE()
#define DEBUG_UART_GPIO_CLK_ENABLE() __HAL_RCC_GPIOA_CLK_ENABLE()

extern UART_HandleTypeDef huart1;

HAL_StatusTypeDef USART1_Init(void);

#endif /* __BSP_UART_H */
