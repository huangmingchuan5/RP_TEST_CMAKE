/*
 * board_init.c —— STM32L431VCTx GCC 平台适配层
*/
#include "board_init.h"
#include "tx_api.h"
#include "tx_initialize.h"
#include "tx_thread.h"
#include "includes.h"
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
    POWER_Init();
    /* HAL 初始化：HAL_InitTick 已重写为空操作，不再占用 SysTick（SysTick 交给 ThreadX） */
    HAL_Init();
}

/* ============================================================
 *  替换 HAL 弱函数：延时/时基用 DWT，SysTick 完全交给 ThreadX
 * ============================================================ */
HAL_StatusTypeDef HAL_InitTick(uint32_t TickPriority)
{
    (void)TickPriority;
    return HAL_OK;
}

void HAL_Delay(uint32_t Delay)
{
    /* 用 DWT 实现毫秒忙等（内核启动前后都可用，BSP 里的延时/消抖依赖此） */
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
