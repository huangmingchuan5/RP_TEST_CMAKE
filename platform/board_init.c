/*
 * board_init.c —— STM32L431VCTx 基础板级初始化（取自 RP_BASE_CMAKE 已测通配置）
 *
 * 1. HAL_Init()：SysTick 1ms、NVIC 优先级分组 4
 * 2. 时钟：MSI 4MHz -> PLL -> SYSCLK 80MHz（与 RP_BASE_CMAKE 一致）
 * 3. 电源域开关 GPIO：PB2(3V3_UNI) / PE7(3V3_RTC) / PE8(3V3_WIFI)
 * 4. 调试串口 USART1：PA9 TX / PA10 RX，115200-8-N-1
 */
#include "board_init.h"

/* 调试串口句柄（retarget.c 中 __io_putchar 使用） */
UART_HandleTypeDef debug_uart_handle = {0};

static void SystemClock_Config(void);
static void Board_Power_Init(void);
static void DebugUart_Init(uint32_t baudrate);

void System_Init(void)
{
    /* HAL 初始化：SysTick 1ms（HAL_Delay / HAL_GetTick 直接可用） */
    HAL_Init();

    /* 时钟 80MHz */
    SystemClock_Config();

    /* 电源域开关（先保证 3V3 电源，再配置外设） */
    Board_Power_Init();

    /* 调试串口 USART1 */
    DebugUart_Init(DEBUG_UART_BAUDRATE);
}

/* ============================================================
 *  SystemClock_Config：MSI 4MHz -> PLL -> SYSCLK 80MHz
 *  参数与 RP_BASE_CMAKE/Core/Src/main.c 完全一致
 * ============================================================ */
static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
    {
        Error_Handler();
    }

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_MSI;
    RCC_OscInitStruct.MSIState = RCC_MSI_ON;
    RCC_OscInitStruct.MSICalibrationValue = 0;
    RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_MSI;
    RCC_OscInitStruct.PLL.PLLM = 1;
    RCC_OscInitStruct.PLL.PLLN = 40;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
    RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
    RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                  RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
    {
        Error_Handler();
    }
}

/* ============================================================
 *  Board_Power_Init：与原 RP_BASE_CMAKE/Core/Src/gpio.c (MX_GPIO_Init) 一致
 *    PB2  3V3_UNI  电源开关：低电平使能
 *    PE7  3V3_RTC  I2C 设备电源：低电平使能
 *    PE8  3V3_WIFI 电源开关：高电平使能
 * ============================================================ */
static void Board_Power_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();

    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    /* PB2  3V3_UNI */
    GPIO_InitStruct.Pin = GPIO_PIN_2;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, GPIO_PIN_RESET);

    /* PE7  3V3_RTC */
    GPIO_InitStruct.Pin = GPIO_PIN_7;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_7, GPIO_PIN_RESET);

    /* PE8  3V3_WIFI */
    GPIO_InitStruct.Pin = GPIO_PIN_8;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_8, GPIO_PIN_SET);
}

/* ============================================================
 *  调试串口 USART1：PA9 TX / PA10 RX，AF7
 * ============================================================ */
static void DebugUart_Init(uint32_t baudrate)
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

/* SysTick 中断：HAL 时基（每 1ms 调一次 HAL_IncTick） */
void SysTick_Handler(void)
{
    HAL_IncTick();
}

void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
    }
}
