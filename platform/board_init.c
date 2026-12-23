/*
 * board_init.c —— STM32H743 最小板级初始化
 *
 * 内容取自原工程 User/bsp/bsp.c 的 System_Init()（MPU_Config / CPU_CACHE_Enable /
 * SystemClock_Config）与 bsp_dwt.c（DWT 延时），去掉所有业务外设与 bsp.h 依赖，
 * 供干净的 RP_TEST_CMAKE 基础工程使用。
 */
#include "board_init.h"
#include <stdio.h>

/* 调试串口句柄（retarget.c 中 __io_putchar 使用） */
UART_HandleTypeDef debug_uart_handle = {0};

static void SystemClock_Config(void);
static void CPU_CACHE_Enable(void);
static void MPU_Config(void);
static void DWT_Init(void);
static void DebugUart_Init(uint32_t baudrate);

/* ============================================================
 *  System_Init
 * ============================================================ */
void System_Init(void)
{
    /* 配置 MPU */
    MPU_Config();

    /* 使能 L1 Cache */
    CPU_CACHE_Enable();

    /* HAL 库初始化（此时为 HSI 64MHz，HAL_InitTick 已在下方重写为空操作） */
    HAL_Init();

    /* 系统时钟 HSE 25MHz -> PLL -> 400MHz */
    SystemClock_Config();

    /* DWT 周期计数器（供 HAL_Delay / bsp_DelayUS 使用） */
    DWT_Init();

    /* 调试串口 USART1 */
    DebugUart_Init(DEBUG_UART_BAUDRATE);
}

/* ============================================================
 *  SystemClock_Config：HSE 25MHz -> SYSCLK 400MHz / HCLK 200MHz
 *  与原工程 bsp.c 中参数完全一致
 * ============================================================ */
static void SystemClock_Config(void)
{
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};

    /* 锁住 SCU (Supply configuration update) */
    MODIFY_REG(PWR->CR3, PWR_CR3_SCUEN, 0);

    /* 电压等级 VOS1 */
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
    while (!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

    /* 使能 HSE，选择 HSE 作为 PLL 时钟源 */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState       = RCC_HSE_ON;
    RCC_OscInitStruct.HSIState       = RCC_HSI_OFF;
    RCC_OscInitStruct.CSIState       = RCC_CSI_OFF;
    RCC_OscInitStruct.PLL.PLLState   = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource  = RCC_PLLSOURCE_HSE;

    RCC_OscInitStruct.PLL.PLLM     = 5;
    RCC_OscInitStruct.PLL.PLLN     = 160;
    RCC_OscInitStruct.PLL.PLLP     = 2;
    RCC_OscInitStruct.PLL.PLLR     = 2;
    RCC_OscInitStruct.PLL.PLLQ     = 4;
    RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
    RCC_OscInitStruct.PLL.PLLRGE    = RCC_PLL1VCIRANGE_2;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler(__FILE__, __LINE__);
    }

    /* 选择 PLL 输出作为系统时钟，AHB=HCLK/2，各 APB = /2 */
    RCC_ClkInitStruct.ClockType = (RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_D1PCLK1 |
                                   RCC_CLOCKTYPE_PCLK1  | RCC_CLOCKTYPE_PCLK2 | RCC_CLOCKTYPE_D3PCLK1);
    RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.SYSCLKDivider  = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.AHBCLKDivider  = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
    RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
    {
        Error_Handler(__FILE__, __LINE__);
    }

    /* IO 高速模式补偿 */
    __HAL_RCC_CSI_ENABLE();
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    HAL_EnableCompensationCell();

    /* D2 域 SRAM1/2/3 时钟（AXI SRAM 上电默认使能） */
    __HAL_RCC_D2SRAM1_CLK_ENABLE();
    __HAL_RCC_D2SRAM2_CLK_ENABLE();
    __HAL_RCC_D2SRAM3_CLK_ENABLE();
    __HAL_RCC_BKPRAM_CLKAM_ENABLE();
    __HAL_RCC_D3SRAM1_CLKAM_ENABLE();
}

/* ============================================================
 *  MPU_Config：与原工程 bsp.c 保持一致
 *  - AXI SRAM (0x24000000, 512K)：Normal, non-cacheable
 *  - FMC 扩展 IO (0x60000000, 64K)：non-cacheable（原 OPEN_AD76061）
 *  - 以太网 DMA 描述符区 (0x30040000, 32K)：non-cacheable
 * ============================================================ */
static void MPU_Config(void)
{
    MPU_Region_InitTypeDef MPU_InitStruct;

    HAL_MPU_Disable();

    /* AXI SRAM：Normal, no cache */
    MPU_InitStruct.Enable           = MPU_REGION_ENABLE;
    MPU_InitStruct.BaseAddress      = 0x24000000;
    MPU_InitStruct.Size             = MPU_REGION_SIZE_512KB;
    MPU_InitStruct.AccessPermission = MPU_REGION_FULL_ACCESS;
    MPU_InitStruct.IsBufferable     = MPU_ACCESS_NOT_BUFFERABLE;
    MPU_InitStruct.IsCacheable      = MPU_ACCESS_NOT_CACHEABLE;
    MPU_InitStruct.IsShareable      = MPU_ACCESS_NOT_SHAREABLE;
    MPU_InitStruct.Number           = MPU_REGION_NUMBER0;
    MPU_InitStruct.TypeExtField     = MPU_TEX_LEVEL1;
    MPU_InitStruct.SubRegionDisable = 0x00;
    MPU_InitStruct.DisableExec      = MPU_INSTRUCTION_ACCESS_ENABLE;
    HAL_MPU_ConfigRegion(&MPU_InitStruct);

    /* FMC 扩展 IO：Device / non-cacheable */
    MPU_InitStruct.Enable           = MPU_REGION_ENABLE;
    MPU_InitStruct.BaseAddress      = 0x60000000;
    MPU_InitStruct.Size             = ARM_MPU_REGION_SIZE_64KB;
    MPU_InitStruct.AccessPermission = MPU_REGION_FULL_ACCESS;
    MPU_InitStruct.IsBufferable     = MPU_ACCESS_BUFFERABLE;
    MPU_InitStruct.IsCacheable      = MPU_ACCESS_NOT_CACHEABLE;
    MPU_InitStruct.IsShareable      = MPU_ACCESS_NOT_SHAREABLE;
    MPU_InitStruct.Number           = MPU_REGION_NUMBER1;
    MPU_InitStruct.TypeExtField     = MPU_TEX_LEVEL0;
    MPU_InitStruct.SubRegionDisable = 0x00;
    MPU_InitStruct.DisableExec      = MPU_INSTRUCTION_ACCESS_ENABLE;
    HAL_MPU_ConfigRegion(&MPU_InitStruct);

    /* 以太网 DMA 描述符区（SRAM3 0x30040000, 32K）：Strongly ordered */
    MPU_InitStruct.Enable           = MPU_REGION_ENABLE;
    MPU_InitStruct.BaseAddress      = 0x30040000;
    MPU_InitStruct.Size             = MPU_REGION_SIZE_32KB;
    MPU_InitStruct.AccessPermission = MPU_REGION_FULL_ACCESS;
    MPU_InitStruct.IsBufferable     = MPU_ACCESS_BUFFERABLE;
    MPU_InitStruct.IsCacheable      = MPU_ACCESS_NOT_CACHEABLE;
    MPU_InitStruct.IsShareable      = MPU_ACCESS_NOT_SHAREABLE;
    MPU_InitStruct.Number           = MPU_REGION_NUMBER3;
    MPU_InitStruct.SubRegionDisable = 0x00;
    MPU_InitStruct.TypeExtField     = MPU_TEX_LEVEL0;
    MPU_InitStruct.DisableExec      = MPU_INSTRUCTION_ACCESS_ENABLE;
    HAL_MPU_ConfigRegion(&MPU_InitStruct);

    HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);
}

static void CPU_CACHE_Enable(void)
{
    SCB_EnableICache();
    SCB_EnableDCache();
}

/* ============================================================
 *  DWT 周期计数器 / 延时
 * ============================================================ */
static void DWT_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL  |= DWT_CTRL_CYCCNTENA_Msk;
}

void bsp_DelayUS(uint32_t us)
{
    uint32_t start;
    uint32_t ticks = us * (SystemCoreClock / 1000000U);

    if (ticks == 0U)
    {
        ticks = 1U;
    }
    start = DWT->CYCCNT;
    while ((DWT->CYCCNT - start) < ticks)
    {
        __NOP();
    }
}

void bsp_DelayMS(uint32_t ms)
{
    while (ms--)
    {
        bsp_DelayUS(1000U);
    }
}

/* ============================================================
 *  替换 HAL 弱函数：延时/时基统一用 DWT，不依赖 SysTick
 *  （SysTick 留给 ThreadX，启用 RTOS 后可直接使用）
 * ============================================================ */
HAL_StatusTypeDef HAL_InitTick(uint32_t TickPriority)
{
    (void)TickPriority;
    return HAL_OK;
}

uint32_t HAL_GetTick(void)
{
    return (uint32_t)(DWT->CYCCNT / (SystemCoreClock / 1000U));
}

void HAL_Delay(uint32_t Delay)
{
    bsp_DelayMS(Delay);
}

/* ============================================================
 *  调试串口 USART1：PA9 TX / PA10 RX，AF7（与原工程 gd_InitUsart1 引脚一致）
 * ============================================================ */
static void DebugUart_Init(uint32_t baudrate)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

    PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_USART1;
    PeriphClkInitStruct.Usart16ClockSelection = RCC_USART16CLKSOURCE_D2PCLK2;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
    {
        Error_Handler(__FILE__, __LINE__);
    }

    __HAL_RCC_USART1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitStruct.Pin       = GPIO_PIN_9 | GPIO_PIN_10;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_PULLUP;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART1;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    debug_uart_handle.Instance          = USART1;
    debug_uart_handle.Init.BaudRate     = baudrate;
    debug_uart_handle.Init.WordLength   = UART_WORDLENGTH_8B;
    debug_uart_handle.Init.StopBits     = UART_STOPBITS_1;
    debug_uart_handle.Init.Parity       = UART_PARITY_NONE;
    debug_uart_handle.Init.Mode         = UART_MODE_TX_RX;
    debug_uart_handle.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    debug_uart_handle.Init.OverSampling = UART_OVERSAMPLING_16;
    debug_uart_handle.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
    debug_uart_handle.Init.ClockPrescaler = UART_PRESCALER_DIV1;
    debug_uart_handle.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
    if (HAL_UART_Init(&debug_uart_handle) != HAL_OK)
    {
        Error_Handler(__FILE__, __LINE__);
    }
}

/* ============================================================
 *  错误处理
 * ============================================================ */
void Error_Handler(char *file, uint32_t line)
{
    __disable_irq();
    printf("\r\n[ERROR] %s:%lu\r\n", file, (unsigned long)line);
    while (1)
    {
    }
}
