/* ============================================================
 *  调试串口 USART1：PA9 TX / PA10 RX，AF7
 * ============================================================ */
#include "main.h"
#include "stm32l4xx_hal.h"

/* 调试串口句柄（retarget.c 中 __io_putchar 使用） */
UART_HandleTypeDef debug_uart_handle = {0};

//串口调试函数
void DebugUart_Init(uint32_t baudrate)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART1;
    PeriphClkInit.Usart1ClockSelection = RCC_USART1CLKSOURCE_PCLK2;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
        Error_Handler();
    }

    __HAL_RCC_USART1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitStruct.Pin = GPIO_PIN_9 | GPIO_PIN_10;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART1;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    debug_uart_handle.Instance = USART1;
    debug_uart_handle.Init.BaudRate = baudrate;
    debug_uart_handle.Init.WordLength = UART_WORDLENGTH_8B;
    debug_uart_handle.Init.StopBits = UART_STOPBITS_1;
    debug_uart_handle.Init.Parity = UART_PARITY_NONE;
    debug_uart_handle.Init.Mode = UART_MODE_TX_RX;
    debug_uart_handle.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    debug_uart_handle.Init.OverSampling = UART_OVERSAMPLING_16;
    debug_uart_handle.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
    debug_uart_handle.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
    if (HAL_UART_Init(&debug_uart_handle) != HAL_OK)
    {
        Error_Handler();
    }
}