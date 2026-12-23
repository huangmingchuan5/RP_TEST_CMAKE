#ifndef __GD_BSP_USART_H
#define __GD_BSP_USART_H

#include "stm32h7xx_hal.h"

#define OPEN_USART1                 1
#define OPEN_USART2                 0
#define OPEN_USART3                 0
#define OPEN_UART4                  0
#define OPEN_UART5                  0
#define OPEN_USART6                 0
#define OPEN_UART7                  0
#define OPEN_UART8                  0
							        
#define Printhandle                 usart1handle
					
#if OPEN_USART1 == 1
#define USART1_BAUDRATE             921600
#define USART1TIMEOUT               10
#endif
#if OPEN_USART2 == 1
#define USART2_BAUDRATE             115200
#define USART2TIMEOUT               10
#endif
#if OPEN_USART3 == 1
#define USART3_BAUDRATE             115200
#define USART3TIMEOUT               10
#endif
#if OPEN_UART4 == 1
#define UART4_BAUDRATE              115200
#define UART4TIMEOUT                10
#endif
#if OPEN_UART5 == 1
#define UART5_BAUDRATE              115200
#define UART5TIMEOUT                10
#endif
#if OPEN_USART6 == 1
#define USART6_BAUDRATE             115200
#define USART6TIMEOUT               10
#endif
#if OPEN_UART7 == 1
#define UART7_BAUDRATE              921600
#define UART7TIMEOUT                10
#endif
#if OPEN_UART8 == 1
#define UART8_BAUDRATE              115200
#define UART8TIMEOUT                10
#endif
					        
#define USART_RECV_BUF_SIZE         1024
#pragma pack(1)
typedef struct tagUsartRecv_T
{
	__IO uint16_t usBufRecvBytes;
    uint8_t Buf[USART_RECV_BUF_SIZE]; 
} UsartRecv_T, *pUsartRecv_T;
#pragma pack()



/*****************************************************************************

                                 配置引脚宏定义

******************************************************************************/
#if OPEN_USART1 == 1
#define USART1_CLK_ENABLE()              __HAL_RCC_USART1_CLK_ENABLE()
#define USART1_TX_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOA_CLK_ENABLE()
#define USART1_TX_GPIO_PORT              GPIOA
#define USART1_TX_PIN                    GPIO_PIN_9
#define USART1_TX_AF                     GPIO_AF7_USART1
#define USART1_RX_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOA_CLK_ENABLE()
#define USART1_RX_GPIO_PORT              GPIOA
#define USART1_RX_PIN                    GPIO_PIN_10
#define USART1_RX_AF                     GPIO_AF7_USART1

extern UART_HandleTypeDef usart1handle;
extern UsartRecv_T tUsart1Recv;
#endif

/**********************************************************************/
#if OPEN_USART2 == 1
#define USART2_CLK_ENABLE()              __HAL_RCC_USART2_CLK_ENABLE()
#define USART2_TX_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOD_CLK_ENABLE()
#define USART2_TX_GPIO_PORT              GPIOD
#define USART2_TX_PIN                    GPIO_PIN_5
#define USART2_TX_AF                     GPIO_AF7_USART2
#define USART2_RX_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOD_CLK_ENABLE()
#define USART2_RX_GPIO_PORT              GPIOD
#define USART2_RX_PIN                    GPIO_PIN_6
#define USART2_RX_AF                     GPIO_AF7_USART2

extern UART_HandleTypeDef usart2handle;
extern UsartRecv_T tUsart2Recv;
#endif

/**********************************************************************/
#if OPEN_USART3 == 1
#define USART3_CLK_ENABLE()              __HAL_RCC_USART3_CLK_ENABLE()
#define USART3_TX_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOB_CLK_ENABLE()
#define USART3_TX_GPIO_PORT              GPIOB
#define USART3_TX_PIN                    GPIO_PIN_10
#define USART3_TX_AF                     GPIO_AF7_USART3
#define USART3_RX_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOB_CLK_ENABLE()
#define USART3_RX_GPIO_PORT              GPIOB
#define USART3_RX_PIN                    GPIO_PIN_11
#define USART3_RX_AF                     GPIO_AF7_USART3

extern UART_HandleTypeDef usart3handle;
extern UsartRecv_T tUsart3Recv;
#endif

/**********************************************************************/
#if OPEN_UART4 == 1
#define UART4_CLK_ENABLE()              __HAL_RCC_UART4_CLK_ENABLE()
#define UART4_TX_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOB_CLK_ENABLE()
#define UART4_TX_GPIO_PORT              GPIOB
#define UART4_TX_PIN                    GPIO_PIN_8
#define UART4_TX_AF                     GPIO_AF8_UART4
#define UART4_RX_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOB_CLK_ENABLE()
#define UART4_RX_GPIO_PORT              GPIOB
#define UART4_RX_PIN                    GPIO_PIN_9
#define UART4_RX_AF                     GPIO_AF8_UART4

extern UART_HandleTypeDef uart4handle;
extern UsartRecv_T tUart4Recv;
#endif

/**********************************************************************/
#if OPEN_UART5 == 1
#define UART5_CLK_ENABLE()              __HAL_RCC_UART5_CLK_ENABLE()
#define UART5_TX_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOB_CLK_ENABLE()
#define UART5_TX_GPIO_PORT              GPIOB
#define UART5_TX_PIN                    GPIO_PIN_13
#define UART5_TX_AF                     GPIO_AF14_UART5
#define UART5_RX_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOB_CLK_ENABLE()
#define UART5_RX_GPIO_PORT              GPIOB
#define UART5_RX_PIN                    GPIO_PIN_12
#define UART5_RX_AF                     GPIO_AF14_UART5

extern UART_HandleTypeDef uart5handle;
extern UsartRecv_T tUart5Recv;
#endif

/**********************************************************************/
#if OPEN_USART6 == 1
#define USART6_CLK_ENABLE()              __HAL_RCC_USART6_CLK_ENABLE()
#define USART6_TX_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOC_CLK_ENABLE()
#define USART6_TX_GPIO_PORT              GPIOC
#define USART6_TX_PIN                    GPIO_PIN_6
#define USART6_TX_AF                     GPIO_AF7_USART6
#define USART6_RX_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOC_CLK_ENABLE()
#define USART6_RX_GPIO_PORT              GPIOC
#define USART6_RX_PIN                    GPIO_PIN_7
#define USART6_RX_AF                     GPIO_AF7_USART6

extern UART_HandleTypeDef usart6handle;
extern UsartRecv_T tUsart6Recv;
#endif

/**********************************************************************/
#if OPEN_UART7 == 1
#define UART7_CLK_ENABLE()              __HAL_RCC_UART7_CLK_ENABLE()
#define UART7_TX_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOF_CLK_ENABLE()
#define UART7_TX_GPIO_PORT              GPIOF
#define UART7_TX_PIN                    GPIO_PIN_7
#define UART7_TX_AF                     GPIO_AF7_UART7
#define UART7_RX_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOF_CLK_ENABLE()
#define UART7_RX_GPIO_PORT              GPIOF
#define UART7_RX_PIN                    GPIO_PIN_6
#define UART7_RX_AF                     GPIO_AF7_UART7

extern UART_HandleTypeDef uart7handle;
extern UsartRecv_T tUart7Recv;
#endif

/**********************************************************************/
#if OPEN_UART8 == 1
#define UART8_CLK_ENABLE()              __HAL_RCC_UART8_CLK_ENABLE()
#define UART8_TX_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOE_CLK_ENABLE()
#define UART8_TX_GPIO_PORT              GPIOE
#define UART8_TX_PIN                    GPIO_PIN_0
#define UART8_TX_AF                     GPIO_AF8_UART8
#define UART8_RX_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOE_CLK_ENABLE()
#define UART8_RX_GPIO_PORT              GPIOE
#define UART8_RX_PIN                    GPIO_PIN_1
#define UART8_RX_AF                     GPIO_AF8_UART8

extern UART_HandleTypeDef uart8handle;
extern UsartRecv_T tUart8Recv;
#endif

/*****************************************************************************

                                  内部配置函数

******************************************************************************/
static void gd_InitUsart1DMA(void);
static void gd_InitUsart2DMA(void);
static void gd_InitUsart3DMA(void);
static void gd_InitUart4DMA(void);
static void gd_InitUart5DMA(void);
static void gd_InitUsart6DMA(void);
static void gd_InitUart7DMA(void);
static void gd_InitUart8DMA(void);

static HAL_StatusTypeDef gd_HAL_UART_DMAStopRx(UART_HandleTypeDef *huart);
static void gd_UsartRecvTimeout(UART_HandleTypeDef *huart);
static void gd_UsartRxCpltCallback(pUsartRecv_T _ptUsartRecv);

/*****************************************************************************

                                  外部调用函数

******************************************************************************/
void gd_InitUsart1(uint32_t _usBaudRate);
void gd_InitUsart2(uint32_t _usBaudRate);
void gd_InitUsart3(uint32_t _usBaudRate);
void gd_InitUart4(uint32_t _usBaudRate);
void gd_InitUart5(uint32_t _usBaudRate);
void gd_InitUsart6(uint32_t _usBaudRate);
void gd_InitUart7(uint32_t _usBaudRate);
void gd_InitUart8(uint32_t _usBaudRate);

void gd_UsartStart(UART_HandleTypeDef *huart, uint32_t _ulTimeoutValue);

void gd_usart_send_string(UART_HandleTypeDef usartxHandle, uint8_t *str);
void gd_usartx_send(UART_HandleTypeDef usartxHandle, uint8_t *sendbuffer, uint16_t sendlength);
int fputc(int ch, FILE *f);

#endif /* __GD_BSP_USART_H */

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/

