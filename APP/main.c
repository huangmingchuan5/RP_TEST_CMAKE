/*
*********************************************************************************************************
*   精简测试：ThreadX 启动任务跑 EEPROM 读写测试
*   - 电源开关：低电平导通（PB2/PE7/PE8 拉低），上电延时 50ms 等电源稳定
*   - 上电执行一次 I2C_Test()（32B 基本写读 + 跨页 16B 写读），之后每 2s 只读打印一次（不磨损 EEPROM）
*   - 按一下 PA0 按键：翻转 LED 并重新执行一次完整写读测试
*********************************************************************************************************
*/

#include "board_init.h"
#include "BSP_LED.h"
#include "BSP_KEY.h"
#include "bsp_uart.h"
#include "bsp_ee.h"
#include <stdio.h>
#include <string.h>

#include "tx_api.h"

#define APP_CFG_TASK_START_PRIO      5u
#define APP_CFG_TASK_START_STK_SIZE  2048u

static TX_THREAD AppTaskStartTCB;
static uint64_t  AppTaskStartStk[APP_CFG_TASK_START_STK_SIZE / 8];

static void AppTaskStart(ULONG thread_input);

int main(void)
{
    System_Init();             /* 时钟80MHz + 电源低电平导通 + 50ms稳定 + 调试串口USART1 115200 */

    LED_GPIO_Config();
    Key_GPIO_Config();

    printf("\r\n========================================\r\n");
    printf("RP_TEST_CMAKE EEPROM Mini Test (I2C1 100kHz)\r\n");
    printf("========================================\r\n");

    tx_kernel_enter();
    while (1) { }
}

void tx_application_define(void *first_unused_memory)
{
    (void)first_unused_memory;
    tx_thread_create(&AppTaskStartTCB, "AppTaskStart", AppTaskStart, 0,
                     &AppTaskStartStk[0], APP_CFG_TASK_START_STK_SIZE,
                     APP_CFG_TASK_START_PRIO, APP_CFG_TASK_START_PRIO,
                     TX_NO_TIME_SLICE, TX_AUTO_START);
}

static void AppTaskStart(ULONG thread_input)
{
    (void)thread_input;

    uint8_t pass = I2C_Test();
    if (pass) { LED_ON; } else { LED_OFF; }

    uint8_t read_back[16];
    uint8_t expect[16];
    for (int i = 0; i < 16; i++) expect[i] = (uint8_t)i;

    while (1)
    {
        /* 按键触发：重跑一次完整写读测试（平时不循环写，保护 EEPROM 寿命） */
        if (Key_Scan(KEY_GPIO_PORT, KEY_PIN) == KEY_ON)
        {
            LED_TOGGLE;
            printf("[KEY] Re-run EEPROM test...\r\n");
            if (I2C_Test()) { LED_ON; } else { LED_OFF; }
        }

        /* 每 2s 只读一次 0x0000 前 16 字节，随时打开串口都能看到结果 */
        uint32_t rs = I2C_EE_BufferRead(read_back, 0x0000, 16);
        int match = (rs == HAL_OK) && (memcmp(read_back, expect, 16) == 0);
        printf("[EE periodic read] st=%lu %s data: ", (unsigned long)rs, match ? "MATCH" : "NO-MATCH");
        for (int i = 0; i < 16; i++) printf("%02X ", read_back[i]);
        printf("\r\n");

        tx_thread_sleep(2 * TX_TIMER_TICKS_PER_SECOND);  /* 2s */
    }
}
