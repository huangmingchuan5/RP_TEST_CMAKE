#include "main.h"


static TX_THREAD AppTaskStartTCB;
static uint64_t  AppTaskStartStk[2048u / 8u];

static TX_THREAD AppTaskKeyTCB;
static uint64_t  AppTaskKeyStk[2048u / 8u];

static TX_THREAD AppTaskEETCB;
static uint64_t  AppTaskEEStk[2048u / 8u];

static TX_THREAD AppTaskRTCTCB;
static uint64_t  AppTaskRTCStk[2048u / 8u];

static TX_THREAD AppTaskIMUTCB;
static uint64_t  AppTaskIMUStk[2048u / 8u];

static TX_THREAD AppTaskFlashTCB;
static uint64_t  AppTaskFlashStk[2048u / 8u];

// static TX_THREAD AppTaskSDTCB;
// static uint64_t  AppTaskSDStk[4096u / 8u];


static void AppTaskStart(ULONG thread_input);
static void AppTaskKey(ULONG thread_input);
static void AppTaskEE(ULONG thread_input);
static void AppTaskRTC(ULONG thread_input);
static void AppTaskIMU(ULONG thread_input);
static void AppTaskFlash(ULONG thread_input);
// static void AppTaskSD(ULONG thread_input);

extern volatile uint8_t  g_led_state;      /* 1=LED点亮, 0=LED熄灭 */   //外部声明不要赋予初值

int main(void)
{   
    POWER_Init();
    System_Init();          //此处初始化POWER电源

    if (SystemClock_Config() != HAL_OK)
    {
        printf("CLock Init Fail");
        while (1) { }
    }
    if (USART1_Init() != HAL_OK)
    {
        printf("USART Init Fail");
        while (1) { }
    }

    printf("\r\n===  RP TEST IS LOADING....... ===\r\n");
    tx_kernel_enter();   /* 正常情况下不会返回 */
    while (1) { }
}

/* 创建启动任务的任务 */
void tx_application_define(void *first_unused_memory)
{
    UINT st;
    (void)first_unused_memory;
   
    //FileX 系统初始化，在创建第一个任务的时候调用
    // fx_system_initialize();   /* FileX 系统初始化，必须在任何 FileX API 之前 */

    st = tx_thread_create(&AppTaskStartTCB, "AppTaskStart", AppTaskStart, 0,
                          &AppTaskStartStk[0], sizeof(AppTaskStartStk),
                          3u, 3u, TX_NO_TIME_SLICE, TX_AUTO_START);

    if (st != TX_SUCCESS)
    {
        printf("[INIT] AppTaskStart create failed  (LED OFF): 0x%02X\r\n", st);
        LED_OFF;
    }
}

/* 启动任务：完成GPIO 初始化后拉起两个测试任务，并周期打印心跳 */
static void AppTaskStart(ULONG thread_input)
{
    UINT st_key, st_ee, st_rtc, st_imu, st_flash, st_sd;
    (void)thread_input;

    LED_GPIO_Config();   /* 初始化 LED(PA2)，默认熄灭 */
    Key_GPIO_Config();   /* 初始化按键(PA0) */

    tx_thread_sleep(20u);   /* 等外设电源稳定 */

    st_key = tx_thread_create(&AppTaskKeyTCB, "AppTaskKey", AppTaskKey, 0,
                              &AppTaskKeyStk[0], sizeof(AppTaskKeyStk),
                              9u, 9u, TX_NO_TIME_SLICE, TX_AUTO_START);
    st_ee  = tx_thread_create(&AppTaskEETCB, "AppTaskEE", AppTaskEE, 0,
                              &AppTaskEEStk[0], sizeof(AppTaskEEStk),
                              5u, 5u, TX_NO_TIME_SLICE, TX_AUTO_START);
    st_rtc = tx_thread_create(&AppTaskRTCTCB, "AppTaskRTC", AppTaskRTC, 0,
                               &AppTaskRTCStk[0], sizeof(AppTaskRTCStk),
                               6u, 6u, TX_NO_TIME_SLICE, TX_AUTO_START);
    st_imu = tx_thread_create(&AppTaskIMUTCB, "AppTaskIMU", AppTaskIMU, 0,
                               &AppTaskIMUStk[0], sizeof(AppTaskIMUStk),
                               7u, 7u, TX_NO_TIME_SLICE, TX_AUTO_START);

    st_flash = tx_thread_create(&AppTaskFlashTCB, "AppTaskFlash", AppTaskFlash, 0,
                               &AppTaskFlashStk[0], sizeof(AppTaskFlashStk),
                               8u, 8u, TX_NO_TIME_SLICE, TX_AUTO_START);
    // st_sd = tx_thread_create(&AppTaskSDTCB, "AppTaskSD", AppTaskSD, 0,
    //                          &AppTaskSDStk[0], sizeof(AppTaskSDStk),
    //                          10u, 10u, TX_NO_TIME_SLICE, TX_AUTO_START);
                             
    if (st_key != TX_SUCCESS)
    {
        printf("[START] AppTaskKey create failed: 0x%02X\r\n", st_key);
    }

    if (st_ee != TX_SUCCESS)
    {
        printf("[START] AppTaskEE create failed: 0x%02X\r\n", st_ee);
    }

    if (st_rtc != TX_SUCCESS)
    {
        printf("[START] AppTaskRTC create failed: 0x%02X\r\n", st_rtc);
    }
    
    if (st_imu != TX_SUCCESS)
    {
        printf("[START] AppTaskIMU create failed: 0x%02X\r\n", st_imu);
    }
    if (st_flash != TX_SUCCESS)
    {
        printf("[START] AppTaskFlash create failed: 0x%02X\r\n", st_flash);
    }
    // if (st_sd != TX_SUCCESS)
    // {
    //     printf("[START] AppTaskSD create failed: 0x%02X\r\n", st_sd);
    // }

    while (1)
    {
        tx_thread_sleep(2000u);
    }
}

/* EEPROM 测试任务：上电自动执行一次，此后根据串口命令标志触发 */
static void AppTaskEE(ULONG thread_input)
{
    (void)thread_input;
    tx_thread_sleep(20u);
    uint32_t st_test = I2C_Test();


    while (1)
    {
        if(st_test == 1)
        {
            LED_ON;
            printf("[EE_TASK] done, result=%s\r\n", "EEPROM_TEST_PASS!!!");
        }
        tx_thread_sleep(2000u);
    }
}


/* 按键 + 串口命令任务：按键消抖后翻转 LED */
static void AppTaskKey(ULONG thread_input)
{
    tx_thread_sleep(20u);
    uint8_t last = KEY_OFF;
    (void)thread_input;

    while (1)
    {
        uint8_t cur = (HAL_GPIO_ReadPin(KEY_GPIO_PORT, KEY_PIN) == KEY_ON) ? KEY_ON : KEY_OFF;
        if (cur != last)            //翻转
        {
            tx_thread_sleep(KEY_DEBOUCE_TIME);   /* 10ms 消抖 */
            cur = (HAL_GPIO_ReadPin(KEY_GPIO_PORT, KEY_PIN) == KEY_ON) ? KEY_ON : KEY_OFF;  //再次判定
            if (cur != last)
            {
                if (cur == KEY_ON)
                {
                    LED_SetState((uint8_t)!g_led_state);                            //g_led_state == 0
                    printf("[KEY] Pressed -> LED %s\r\n", g_led_state ? "ON" : "OFF");
                }
                else
                {
                    printf("[KEY] Released (LED stays %s)\r\n", g_led_state ? "ON" : "OFF");
                }
                last = cur;
            }
        }
        tx_thread_sleep(10u);
    }
}


/* RTC 测试任务： */
static void AppTaskRTC(ULONG thread_input)
{
    tx_thread_sleep(20u);
    DS3231_TimeTypeDef t;
    DS3231_DateTypeDef d;
    (void)thread_input;

    if (RTC_Test() == 1U)
    {
        printf("[RTC_TASK] RTC_TEST_PASS!!!\r\n");
    }
    else
    {
        printf("[RTC_TASK] RTC_TEST_FAIL!!!\r\n");
    }

    while (1)
    {
        if (RTC_GetTimeAndDate(&t, &d) == HAL_OK)
        {
            printf("[RTC] 20%02u-%02u-%02u wd=%u %02u:%02u:%02u\r\n",
                   (unsigned)d.Year, (unsigned)d.Month, (unsigned)d.Date,
                   (unsigned)d.WeekDay, (unsigned)t.Hours,
                   (unsigned)t.Minutes, (unsigned)t.Seconds);
        }
        tx_thread_sleep(1000u);
    }

}

static void AppTaskIMU(ULONG thread_input)
{
    tx_thread_sleep(20u);
    IMU_Data_t d;
    (void)thread_input;

    if (IMU_Test() == 0u)
    {
        printf("[IMU_TASK] IMU_TEST_FAIL!!!\r\n");
        while (1) { tx_thread_sleep(2000u); }
    }
    printf("[IMU_TASK] IMU_TEST_PASS!!!\r\n");

    while (1)
    {
        if (IMU_ReadData(&d) == HAL_OK)
        {
            printf("[IMU] A=[%+.3f %+.3f %+.3f]g G=[%+.2f %+.2f %+.2f]dps T=%.2fC\r\n",
                   d.ax_g, d.ay_g, d.az_g,
                   d.gx_dps, d.gy_dps, d.gz_dps, d.temp_c);
        }
        tx_thread_sleep(500u);
    }
}

/* Flash 测试任务：上电自动执行一次（破坏性：擦除 sector0/1，仅空片/测试区可跑） */
static void AppTaskFlash(ULONG thread_input)
{
    tx_thread_sleep(20u);
    (void)thread_input;
    printf("[FLASH_TASK] FLASH_TEST_%s!!!\r\n",
           (FLASH_Test() != 0u) ? "PASS" : "FAIL");
    tx_thread_sleep(20000);
}


// /* SD 卡 FileX 测试任务：初始化 SDMMC1 后列根目录并打印剩余容量 */
// static void AppTaskSD(ULONG thread_input)
// {
//     tx_thread_sleep(20u);
//     (void)thread_input;

//     printf("[SD_TASK] start\r\n");

//     if (BSP_SD_Init() != MSD_OK)
//     {
//         printf("[SD_TASK] BSP_SD_Init FAIL!!!\r\n");
//         tx_thread_sleep(TX_WAIT_FOREVER);
//     }

//     // ViewRootDir();

//     printf("[SD_TASK] done\r\n");
//     tx_thread_sleep(TX_WAIT_FOREVER);
// }



