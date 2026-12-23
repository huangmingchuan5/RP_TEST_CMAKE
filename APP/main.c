/*
 * main.c —— RP_TEST_CMAKE (STM32L431VCTx) 最小应用框架
 *
 * 复刻 RP_BASE_CMAKE 已测逻辑：上电初始化 -> 按键按下翻转 LED，并通过 USART1 打印。
 * 业务代码请放在 APP/ 或 BSP/ 下（CMake 自动收集，无需改 CMakeLists.txt）。
 */
#include "board_init.h"
#include "BSP_LED.h"
#include "BSP_KEY.h"
#include <stdio.h>


int main(void)
{
    /* 板级初始化：HAL_Init / 时钟 MSI+PLL 80MHz / 3V3 电源开关 / 调试串口 USART1(115200) */
    System_Init();

    /* 已测外设：LED(PA2) / KEY(PA0) */
    LED_GPIO_Config();
    Key_GPIO_Config();
    printf("\r\n[RP_TEST_CMAKE] boot ok, SYSCLK = %lu Hz, build %s %s\r\n",
           (unsigned long)HAL_RCC_GetSysClockFreq(), __DATE__, __TIME__);

    while (1)
    {
        if (Key_Scan(KEY_GPIO_PORT, KEY_PIN) == KEY_ON)
        {
            LED_TOGGLE;
            printf("[KEY] pressed -> LED toggled\r\n");
        }
    }
}
