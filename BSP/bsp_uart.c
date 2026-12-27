#include "includes.h"

UART_HandleTypeDef huart1;

/**
  * @brief  初始化调试串口 USART1 (115200-8-N-1)
  * @retval HAL_OK 成功，其余值失败
  */
HAL_StatusTypeDef USART1_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

    /* USART1 内核时钟显式选 PCLK2 (80MHz)（复位默认值，保持与原 CMake 工程一致） */
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART1;
    PeriphClkInit.Usart1ClockSelection = RCC_USART1CLKSOURCE_PCLK2;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
        return HAL_ERROR;
    }

    DEBUG_UART_CLK_ENABLE();
    DEBUG_UART_GPIO_CLK_ENABLE();

    GPIO_InitStruct.Pin       = DEBUG_UART_TX_PIN | DEBUG_UART_RX_PIN;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = DEBUG_UART_GPIO_AF;
    HAL_GPIO_Init(DEBUG_UART_GPIO_PORT, &GPIO_InitStruct);

    huart1.Instance          = DEBUG_UART;
    huart1.Init.BaudRate     = DEBUG_UART_BAUDRATE;
    huart1.Init.WordLength   = UART_WORDLENGTH_8B;
    huart1.Init.StopBits     = UART_STOPBITS_1;
    huart1.Init.Parity       = UART_PARITY_NONE;
    huart1.Init.Mode         = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    return HAL_UART_Init(&huart1);
}
