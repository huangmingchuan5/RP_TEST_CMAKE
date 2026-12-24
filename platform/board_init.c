/*
 * board_init.c —— STM32L431VCTx 基础板级初始化（取自 RP_BASE_CMAKE 已测通配置）
 *
 * 1. HAL_Init()：SysTick 1ms、NVIC 优先级分组 4
 * 2. 时钟：MSI 4MHz -> PLL -> SYSCLK 80MHz（与 RP_BASE_CMAKE 一致）
 * 3. 电源域开关 GPIO：PB2(3V3_UNI) / PE7(3V3_RTC) / PE8(3V3_WIFI)
 * 4. 调试串口 USART1：PA9 TX / PA10 RX，115200-8-N-1
 */
#include "board_init.h"
#include "bsp_uart.h"
#include "tx_api.h"
#include "tx_initialize.h"
#include "tx_thread.h"

static void SystemClock_Config(void);
static void Board_Power_Init(void);

static void DWT_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL  |= DWT_CTRL_CYCCNTENA_Msk;
}

void System_Init(void)
{
    /* 使能 FPU（Cortex-M4F：ThreadX 端口与浮点运算都需要） */
    SCB->CPACR |= (0xFUL << 20U);
    __DSB();
    __ISB();

    /* DWT 周期计数器（供 HAL_Delay / HAL_GetTick 使用，不占用 SysTick） */
    DWT_Init();

    /* HAL 初始化：HAL_InitTick 已重写为空操作，不再占用 SysTick（SysTick 交给 ThreadX） */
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
 *  Board_Power_Init：板级电源支路开关（实测 P-MOS 低电平导通）
 *    PB2  3V3_UNI     通用电源：低电平导通（橙灯/Flash/传感器/SD）
 *    PE7  3V3_RTC/EE  RTC + EEPROM 电源（含 I2C 上拉电阻电源）：低电平导通
 *    PE8  3V3_WIFI    Wi-Fi 支路电源：低电平导通
 *  拉低导通后延时 50ms，等电源轨电压建立与 EEPROM 内部上电复位(POR)完成
 * ============================================================ */
static void Board_Power_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();

    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    /* PB2  3V3_UNI：低电平导通 */
    GPIO_InitStruct.Pin = GPIO_PIN_2;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, GPIO_PIN_RESET);

    /* PE7  3V3_RTC/EE：低电平导通 */
    GPIO_InitStruct.Pin = GPIO_PIN_7;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_7, GPIO_PIN_RESET);

    /* PE8  3V3_WIFI：低电平导通 */
    GPIO_InitStruct.Pin = GPIO_PIN_8;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_8, GPIO_PIN_RESET);

    HAL_Delay(50);  /* 电源轨稳定 + EEPROM POR 时间（HAL_Delay 为 DWT 忙等，内核前可用） */
}



/* ============================================================
 *  替换 HAL 弱函数：延时/时基用 DWT，SysTick 完全交给 ThreadX
 *  （SysTick_Handler 由 ThreadX/ports/cortex_m4/gnu 的 tx_initialize_low_level.S 提供）
 * ============================================================ */
HAL_StatusTypeDef HAL_InitTick(uint32_t TickPriority)
{
    (void)TickPriority;
    return HAL_OK;
}

void HAL_Delay(uint32_t Delay)
{
    /* 用 DWT 实现毫秒忙等（内核启动前后都可用，BSP_KEY 消抖依赖此） */
    uint32_t ticks_per_ms = SystemCoreClock / 1000U;
    uint32_t start = DWT->CYCCNT;
    while (Delay--)
    {
        while ((DWT->CYCCNT - start) < ticks_per_ms)
        {
            __NOP();
        }
        start += ticks_per_ms;
    }
}

uint32_t HAL_GetTick(void)
{
    if (_tx_thread_system_state == TX_INITIALIZE_IS_FINISHED)
    {
        /* ThreadX 运行后直接用内核 tick（配置为 1000Hz，即 1ms） */
        return (uint32_t)_tx_time_get();
    }
    /* 内核启动前：DWT 换算毫秒 */
    return (uint32_t)(DWT->CYCCNT / (SystemCoreClock / 1000U));
}

void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
    }
}
