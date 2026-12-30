/**
 * @file    bsp_rtc.h
 * @brief   DS3231MZ 外部实时时钟驱动接口（STM32L431VCTx / I2C2 / PE9 EXTI）
 * @author  残橘子
 * @par Public API
 *      - RTC_CLK_Config        初始化 I2C2 与 DS3231MZ 控制寄存器
 *      - RTC_IsTimeLost        查询 OSF，判断掉电后时间是否已丢失
 *      - RTC_TimeAndDate_Set   使用头文件默认宏设置时间/日期
 *      - RTC_SetTimeAndDate    写入指定时间/日期并清除 OSF
 *      - RTC_GetTimeAndDate    一次读取时间/日期
 *      - RTC_AlarmSet          使用头文件默认宏配置闹钟
 *      - RTC_SetAlarm          配置闹钟并开启 PE9 外部中断
 *      - RTC_AlarmEnable       使能/关闭指定闹钟中断位
 *      - RTC_AlarmClearFlag    清除闹钟标志并释放 INT#/SQW
 *      - RTC_AlarmTakeFlag     取出并清除 EXTI 闹钟事件标志（线程安全）
 *      - RTC_ReadTemperature   读取片内温度传感器
 *      - RTC_Test              驱动自测，需在 ThreadX 线程上下文调用
 *      - RTC_INT_IRQCallback   闹钟中断业务回调（可被其他 EXTI 回调复用）
 *
 * @note    硬件连接：
 *            PB10 -> I2C2_SCL (AF4，外部 4.7K 上拉)
 *            PB11 -> I2C2_SDA (AF4，外部 4.7K 上拉)
 *            PE9  -> INT#/SQW (外部 10K 上拉，开漏低有效)
 *          调用 RTC_CLK_Config() 前需由 POWER_Init() 打开 3V3_RTC 电源轨。
 */
#ifndef BSP_RTC_H
#define BSP_RTC_H

#include "stm32l4xx_hal.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ==================== I2C2 / EXTI 硬件资源 ==================== */
extern I2C_HandleTypeDef            hi2c2;
#define RTC_I2C_HANDLE              hi2c2

/* I2C2 相关配置 */
#define RTC_I2C_INSTANCE            I2C2
#define RTC_I2C_CLK_ENABLE()        __HAL_RCC_I2C2_CLK_ENABLE()
#define RTC_I2C_FORCE_RESET()       __HAL_RCC_I2C2_FORCE_RESET()
#define RTC_I2C_RELEASE_RESET()     __HAL_RCC_I2C2_RELEASE_RESET()

/* PCLK1 = 80MHz 时 100kHz 对应的 TIMINGR；切换系统主频后需同步更新 */
#define RTC_I2C_TIMING              0x10D19CE4U

//PB10 --> SCL
#define RTC_I2C_SCL_GPIO_PORT       GPIOB
#define RTC_I2C_SCL_GPIO_CLK_EN()   __HAL_RCC_GPIOB_CLK_ENABLE()
#define RTC_I2C_SCL_PIN             GPIO_PIN_10
#define RTC_I2C_SCL_AF              GPIO_AF4_I2C2

//PB11 --> SDA
#define RTC_I2C_SDA_GPIO_PORT       GPIOB
#define RTC_I2C_SDA_GPIO_CLK_EN()   __HAL_RCC_GPIOB_CLK_ENABLE()
#define RTC_I2C_SDA_PIN             GPIO_PIN_11
#define RTC_I2C_SDA_AF              GPIO_AF4_I2C2

//PE9 --> RTC 中断引脚
#define RTC_INT_GPIO_PORT           GPIOE
#define RTC_INT_GPIO_CLK_EN()       __HAL_RCC_GPIOE_CLK_ENABLE()
#define RTC_INT_PIN                 GPIO_PIN_9
#define RTC_INT_EXTI_IRQn           EXTI9_5_IRQn



/* ==================== DS3231MZ 参数与寄存器定义 ==================== */
/* 7位地址 0x68，STM32 HAL 要求左移 1 位：写 0xD0 / 读 0xD1 */
#define DS3231_I2C_ADDR             (0x68U << 1)
#define DS3231_I2C_TIMEOUT          100U

/* 原理图 Pin1 (32KHZ) 悬空，设为 1 可关闭输出以降低 VBAT 耗电 */
#define DS3231_DISABLE_32KHZ_OUT    1U

/* 寄存器地址表 */
#define DS3231_REG_SECONDS          0x00U
#define DS3231_REG_MINUTES          0x01U
#define DS3231_REG_HOURS            0x02U
#define DS3231_REG_DAY              0x03U
#define DS3231_REG_DATE             0x04U
#define DS3231_REG_MONTH            0x05U
#define DS3231_REG_YEAR             0x06U
#define DS3231_REG_ALARM1_SEC       0x07U
#define DS3231_REG_ALARM1_MIN       0x08U
#define DS3231_REG_ALARM1_HOUR      0x09U
#define DS3231_REG_ALARM1_DAYDATE   0x0AU
#define DS3231_REG_ALARM2_MIN       0x0BU
#define DS3231_REG_ALARM2_HOUR      0x0CU
#define DS3231_REG_ALARM2_DAYDATE   0x0DU
#define DS3231_REG_CONTROL          0x0EU               //控制寄存器
#define DS3231_REG_STATUS           0x0FU
#define DS3231_REG_AGING            0x10U
#define DS3231_REG_TEMP_MSB         0x11U
#define DS3231_REG_TEMP_LSB         0x12U

/* 控制寄存器 (0x0E) 位定义 */
#define DS3231_CTRL_EOSC            (1U << 7)   /* 0:使能振荡器(VBAT模式)  1:停止 */
#define DS3231_CTRL_BBSQW           (1U << 6)   /* 备用电池供电下 1Hz 方波使能 */
#define DS3231_CTRL_CONV            (1U << 5)   /* 手动触发一次温度转换与温补 */
#define DS3231_CTRL_INTCN           (1U << 2)   /* 1:闹钟中断输出  0:1Hz 方波输出 */
#define DS3231_CTRL_A2IE            (1U << 1)   /* 闹钟 2 中断使能 */
#define DS3231_CTRL_A1IE            (1U << 0)   /* 闹钟 1 中断使能 */

/* 状态寄存器 (0x0F) 位定义 */
#define DS3231_STAT_OSF             (1U << 7)   /* 振荡器停止标志(写0清除) OSF == 1 --> RTC曾经停止过 */
#define DS3231_STAT_EN32KHZ         (1U << 3)   /* 32.768kHz 输出使能 */
#define DS3231_STAT_BSY             (1U << 2)   /* 温度转换忙标志(只读) */
#define DS3231_STAT_A2F             (1U << 1)   /* 闹钟 2 标志(仅可写0清除) */
#define DS3231_STAT_A1F             (1U << 0)   /* 闹钟 1 标志(仅可写0清除) */

/* 小时寄存器 / 闹钟寄存器标志位 */
#define DS3231_BIT_HOUR_12          (1U << 6)   /* 1:12小时制  0:24小时制 */
#define DS3231_BIT_HOUR_PM          (1U << 5)   /* 12小时制下 1:PM  0:AM */
#define DS3231_BIT_MONTH_CENTURY    (1U << 7)   /* 世纪位 */
#define DS3231_BIT_ALARM_MASK       (1U << 7)   /* A1Mx / A2Mx 屏蔽位 */
#define DS3231_BIT_DYDT             (1U << 6)   /* 1:按星期匹配  0:按日期匹配 */

/* ==================== 制式与闹钟模式宏 ==================== */
#define DS3231_HOURFORMAT_24        0U
#define DS3231_HOURFORMAT12_AM      1U
#define DS3231_HOURFORMAT12_PM      2U

#define DS3231_ALARM_1              1U
#define DS3231_ALARM_2              2U
#define DS3231_ALARM_BOTH           3U

#define DS3231_ALARM_DATE           0U
#define DS3231_ALARM_WEEKDAY        1U

/* 闹钟 1 匹配模式 (对应手册 Table 3) */
#define DS3231_A1_EVERY_SEC         0U  /* 每秒触发一次 */
#define DS3231_A1_MATCH_SEC         1U  /* 秒匹配触发 */
#define DS3231_A1_MATCH_MIN_SEC     2U  /* 分、秒匹配触发 */
#define DS3231_A1_MATCH_HMS         3U  /* 时、分、秒匹配触发(默认，等效原工程屏蔽日期) */
#define DS3231_A1_MATCH_DHMS        4U  /* 日/星期 + 时、分、秒匹配触发 */

/* 闹钟 2 匹配模式 (无秒寄存器，对应手册 Table 3) */
#define DS3231_A2_EVERY_MIN         0U  /* 每分钟 00 秒触发 */
#define DS3231_A2_MATCH_MIN         1U  /* 分匹配触发 */
#define DS3231_A2_MATCH_HM          2U  /* 时、分匹配触发 */
#define DS3231_A2_MATCH_DHM         3U  /* 日/星期 + 时、分匹配触发 */

/* ==================== 默认时间与闹钟宏定义 ==================== */
/* 时间格式：DS3231_HOURFORMAT_24 / DS3231_HOURFORMAT12_AM / DS3231_HOURFORMAT12_PM */
#define RTC_H12_AMorPM              DS3231_HOURFORMAT_24
#define HOURS                       1          /* 24小时制: 0~23; 12小时制: 1~12 */
#define MINUTES                     1          /* 0~59 */
#define SECONDS                     1          /* 0~59 */

/* 日期宏定义 */
#define WEEKDAY                     1          /* 1~7 (连续顺序即可，由用户约定) */
#define DATE                        1          /* 1~31 */
#define MONTH                       1          /* 1~12 */
#define YEAR                        1          /* 0~99 (对应 2000~2099) */

/* 闹钟宏定义 */
#define RTC_Alarm_X                 DS3231_ALARM_1
#define ALARM_HOURS                 1          /* 0~23 (或 1~12) */
#define ALARM_MINUTES               1          /* 0~59 */
#define ALARM_SECONDS               10         /* 0~59 (仅 Alarm 1 有效) */
#define ALARM_MASK                  DS3231_A1_MATCH_HMS
#define ALARM_DATE_WEEKDAY_SEL      DS3231_ALARM_DATE
#define ALARM_DATE_WEEKDAY          1          /* 日期: 1~31; 星期: 1~7 */

/* ==================== 数据结构体 ==================== */
typedef struct
{
    uint8_t Hours;          /* 24h: 0~23, 12h: 1~12 */
    uint8_t Minutes;        /* 0~59 */
    uint8_t Seconds;        /* 0~59 */
    uint8_t TimeFormat;     /* DS3231_HOURFORMAT_24 / 12_AM / 12_PM */
} DS3231_TimeTypeDef;

typedef struct
{
    uint8_t WeekDay;        /* 1~7 */
    uint8_t Month;          /* 1~12 */
    uint8_t Date;           /* 1~31 */
    uint8_t Year;           /* 0~99 */
    uint8_t Century;        /* 0 或 1 */
} DS3231_DateTypeDef;

typedef struct
{
    uint8_t Alarm;              /* DS3231_ALARM_1 或 DS3231_ALARM_2 */
    uint8_t AlarmMask;          /* DS3231_A1_xxx 或 DS3231_A2_xxx */
    uint8_t DateWeekDaySel;     /* DS3231_ALARM_DATE 或 DS3231_ALARM_WEEKDAY */
    uint8_t DateWeekDay;        /* 日期: 1~31, 星期: 1~7 */
    DS3231_TimeTypeDef AlarmTime;
} DS3231_AlarmTypeDef;

/* ==================== 对外函数声明 ==================== */
HAL_StatusTypeDef RTC_CLK_Config(void);
uint8_t           RTC_IsTimeLost(void);
HAL_StatusTypeDef RTC_TimeAndDate_Set(void);
HAL_StatusTypeDef RTC_SetTimeAndDate(const DS3231_TimeTypeDef *time,
                                     const DS3231_DateTypeDef *date);
HAL_StatusTypeDef RTC_GetTimeAndDate(DS3231_TimeTypeDef *time,
                                     DS3231_DateTypeDef *date);
HAL_StatusTypeDef RTC_AlarmSet(void);
HAL_StatusTypeDef RTC_SetAlarm(const DS3231_AlarmTypeDef *alarm);
HAL_StatusTypeDef RTC_AlarmEnable(uint8_t alarm, uint8_t enable);
HAL_StatusTypeDef RTC_AlarmClearFlag(uint8_t alarm);
uint8_t           RTC_AlarmTakeFlag(void);
HAL_StatusTypeDef RTC_ReadTemperature(float *temp_c);
void              RTC_INT_IRQCallback(void);
uint8_t           RTC_Test(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_RTC_H */
