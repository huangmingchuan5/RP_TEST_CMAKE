/**
 * @file    bsp_rtc.c
 * @brief   DS3231MZ 外部实时时钟驱动（STM32L431VCTx / I2C2 / PE9 EXTI）
 * @author  残橘子
 * @note    硬件连接：
 *            PB10 -> I2C2_SCL (AF4，外部 4.7K 上拉)
 *            PB11 -> I2C2_SDA (AF4，外部 4.7K 上拉)
 *            PE9  -> INT#/SQW (外部 10K 上拉，开漏低有效)
 *          I2C2 时钟源固定为 PCLK1=80MHz，TIMING=0x10D19CE4 对应 100kHz。
 */
#include "includes.h"

#ifndef DS3231_USE_EXTERNAL_I2C
I2C_HandleTypeDef hi2c2;
#endif

/* ISR 置位、任务上下文清零，读写均按跨上下文共享变量处理 */
static volatile uint8_t s_alarm_flag = 0U;
static uint8_t s_inited = 0U;

/* ==================== 内部辅助函数 ==================== */

static uint8_t DS3231_Bin2Bcd(uint8_t value)
{
    return (uint8_t)(((value / 10U) << 4) | (value % 10U));
}

static uint8_t DS3231_Bcd2Bin(uint8_t value)
{
    return (uint8_t)(((value >> 4) * 10U) + (value & 0x0FU));
}

static uint8_t DS3231_EncodeHour(uint8_t hours, uint8_t time_format)
{
    if (time_format == DS3231_HOURFORMAT_24)
    {
        return (uint8_t)(DS3231_Bin2Bcd(hours) & 0x3FU);
    }
    else
    {
        uint8_t reg = (uint8_t)(DS3231_BIT_HOUR_12 |
                                (DS3231_Bin2Bcd(hours) & 0x1FU));
        if (time_format == DS3231_HOURFORMAT12_PM)
        {
            reg |= DS3231_BIT_HOUR_PM;
        }
        return reg;
    }
}

static void DS3231_DecodeHour(uint8_t reg, uint8_t *hours,
                              uint8_t *time_format)
{
    if ((reg & DS3231_BIT_HOUR_12) != 0U)
    {
        *time_format = ((reg & DS3231_BIT_HOUR_PM) != 0U)
                           ? DS3231_HOURFORMAT12_PM
                           : DS3231_HOURFORMAT12_AM;
        *hours = DS3231_Bcd2Bin((uint8_t)(reg & 0x1FU));
    }
    else
    {
        *time_format = DS3231_HOURFORMAT_24;
        *hours = DS3231_Bcd2Bin((uint8_t)(reg & 0x3FU));
    }
}

static uint8_t DS3231_IsValidTime(const DS3231_TimeTypeDef *time)
{
    if ((time->Seconds > 59U) || (time->Minutes > 59U))
    {
        return 0U;
    }
    if (time->TimeFormat == DS3231_HOURFORMAT_24)
    {
        return (time->Hours <= 23U) ? 1U : 0U;
    }
    if ((time->TimeFormat == DS3231_HOURFORMAT12_AM) ||
        (time->TimeFormat == DS3231_HOURFORMAT12_PM))
    {
        return ((time->Hours >= 1U) && (time->Hours <= 12U)) ? 1U : 0U;
    }
    return 0U;
}

static uint8_t DS3231_IsValidDate(const DS3231_DateTypeDef *date)
{
    if ((date->WeekDay < 1U) || (date->WeekDay > 7U))
    {
        return 0U;
    }
    if ((date->Date < 1U) || (date->Date > 31U))
    {
        return 0U;
    }
    if ((date->Month < 1U) || (date->Month > 12U))
    {
        return 0U;
    }
    if ((date->Year > 99U) || (date->Century > 1U))
    {
        return 0U;
    }
    return 1U;
}

static HAL_StatusTypeDef DS3231_WriteRegs(uint8_t reg, uint8_t *data,
                                          uint16_t len)
{
    return HAL_I2C_Mem_Write(&RTC_I2C_HANDLE, DS3231_I2C_ADDR, reg,
                             I2C_MEMADD_SIZE_8BIT, data, len,
                             DS3231_I2C_TIMEOUT);
}

static HAL_StatusTypeDef DS3231_ReadRegs(uint8_t reg, uint8_t *data,
                                         uint16_t len)
{
    return HAL_I2C_Mem_Read(&RTC_I2C_HANDLE, DS3231_I2C_ADDR, reg,
                            I2C_MEMADD_SIZE_8BIT, data, len,
                            DS3231_I2C_TIMEOUT);
}

/**
  * @brief  更新状态寄存器 (0x0F)，仅清除 clear_mask 指定的位
  * @note   A1F/A2F 仅在写入 0 时清零、写入 1 保持不变，避免读-改-写期间误清闹钟标志
  */
static HAL_StatusTypeDef DS3231_ClearStatusBits(uint8_t clear_mask)
{
    uint8_t status = 0U;
    HAL_StatusTypeDef ret;

    ret = DS3231_ReadRegs(DS3231_REG_STATUS, &status, 1U);
    if (ret != HAL_OK)
    {
        return ret;
    }

    status = (uint8_t)(((status & 0x8FU) | DS3231_STAT_A1F |
                        DS3231_STAT_A2F) &
                       (uint8_t)(~clear_mask));
    return DS3231_WriteRegs(DS3231_REG_STATUS, &status, 1U);
}

/**
  * @brief  设置/清除闹钟中断使能位，并使能时确保 INTCN=1（中断输出模式）
  */
static HAL_StatusTypeDef DS3231_AlarmIrqEnable(uint8_t alarm, uint8_t enable)
{
    uint8_t ctrl = 0U;
    uint8_t mask;
    HAL_StatusTypeDef ret;

    if (alarm == DS3231_ALARM_1)
    {
        mask = DS3231_CTRL_A1IE;
    }
    else if (alarm == DS3231_ALARM_2)
    {
        mask = DS3231_CTRL_A2IE;
    }
    else if (alarm == DS3231_ALARM_BOTH)
    {
        mask = (uint8_t)(DS3231_CTRL_A1IE | DS3231_CTRL_A2IE);
    }
    else
    {
        return HAL_ERROR;
    }

    ret = DS3231_ReadRegs(DS3231_REG_CONTROL, &ctrl, 1U);
    if (ret != HAL_OK)
    {
        return ret;
    }

    if (enable != 0U)
    {
        ctrl |= (uint8_t)(DS3231_CTRL_INTCN | mask);
    }
    else
    {
        ctrl &= (uint8_t)(~mask);
    }

    return DS3231_WriteRegs(DS3231_REG_CONTROL, &ctrl, 1U);
}

static void DS3231_SoftDelay(void)
{
    for (volatile uint32_t i = 0; i < 3000U; i++)
    {
        __NOP();
    }
}

/**************************************进行I2C相关引脚和模式的配置****************************************************/
/**
  * @brief  按手册建议执行 I2C 总线恢复，防止 MCU 软复位导致从机拉死 SDA
  */
static void DS3231_I2C_BusRecover(void)
{
    GPIO_InitTypeDef gpio = {0};

    RTC_I2C_SCL_GPIO_CLK_EN();
    RTC_I2C_SDA_GPIO_CLK_EN();

    /* 先预置 ODR=1 再切换为开漏输出，避免 MODER 切换瞬间把总线拉低 */
    HAL_GPIO_WritePin(RTC_I2C_SDA_GPIO_PORT, RTC_I2C_SDA_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(RTC_I2C_SCL_GPIO_PORT, RTC_I2C_SCL_PIN, GPIO_PIN_SET);

    gpio.Mode = GPIO_MODE_OUTPUT_OD;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;

    gpio.Pin = RTC_I2C_SCL_PIN;
    HAL_GPIO_Init(RTC_I2C_SCL_GPIO_PORT, &gpio);

    gpio.Pin = RTC_I2C_SDA_PIN;
    HAL_GPIO_Init(RTC_I2C_SDA_GPIO_PORT, &gpio);

    DS3231_SoftDelay();

    for (uint8_t i = 0U; i < 9U; i++)
    {
        if (HAL_GPIO_ReadPin(RTC_I2C_SDA_GPIO_PORT, RTC_I2C_SDA_PIN) ==
            GPIO_PIN_SET)
        {
            break;
        }
        HAL_GPIO_WritePin(RTC_I2C_SCL_GPIO_PORT, RTC_I2C_SCL_PIN,
                          GPIO_PIN_RESET);
        DS3231_SoftDelay();
        HAL_GPIO_WritePin(RTC_I2C_SCL_GPIO_PORT, RTC_I2C_SCL_PIN,
                          GPIO_PIN_SET);
        DS3231_SoftDelay();
    }

    /* 产生 START + STOP 将 DS3231MZ 内部状态机复位至空闲态 */
    HAL_GPIO_WritePin(RTC_I2C_SDA_GPIO_PORT, RTC_I2C_SDA_PIN,
                      GPIO_PIN_RESET);
    DS3231_SoftDelay();
    HAL_GPIO_WritePin(RTC_I2C_SCL_GPIO_PORT, RTC_I2C_SCL_PIN,
                      GPIO_PIN_RESET);
    DS3231_SoftDelay();
    HAL_GPIO_WritePin(RTC_I2C_SCL_GPIO_PORT, RTC_I2C_SCL_PIN, GPIO_PIN_SET);
    DS3231_SoftDelay();
    HAL_GPIO_WritePin(RTC_I2C_SDA_GPIO_PORT, RTC_I2C_SDA_PIN, GPIO_PIN_SET);
    DS3231_SoftDelay();
}

static HAL_StatusTypeDef DS3231_I2C_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    RCC_PeriphCLKInitTypeDef periph_clk = {0};

    DS3231_I2C_BusRecover();

    periph_clk.PeriphClockSelection = RCC_PERIPHCLK_I2C2;
    periph_clk.I2c2ClockSelection   = RCC_I2C2CLKSOURCE_PCLK1;
    if (HAL_RCCEx_PeriphCLKConfig(&periph_clk) != HAL_OK)
    {
        return HAL_ERROR;
    }

    RTC_I2C_SCL_GPIO_CLK_EN();
    RTC_I2C_SDA_GPIO_CLK_EN();

    gpio.Mode  = GPIO_MODE_AF_OD;
    gpio.Pull  = GPIO_NOPULL;    /* 板载 R204/R206 已提供 4.7K 外部上拉 */
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;

    gpio.Pin       = RTC_I2C_SCL_PIN;
    gpio.Alternate = RTC_I2C_SCL_AF;
    HAL_GPIO_Init(RTC_I2C_SCL_GPIO_PORT, &gpio);

    gpio.Pin       = RTC_I2C_SDA_PIN;
    gpio.Alternate = RTC_I2C_SDA_AF;
    HAL_GPIO_Init(RTC_I2C_SDA_GPIO_PORT, &gpio);

    RTC_I2C_CLK_ENABLE();
    RTC_I2C_FORCE_RESET();
    RTC_I2C_RELEASE_RESET();

    RTC_I2C_HANDLE.Instance              = RTC_I2C_INSTANCE;
    RTC_I2C_HANDLE.Init.Timing           = RTC_I2C_TIMING;
    RTC_I2C_HANDLE.Init.OwnAddress1      = 0;
    RTC_I2C_HANDLE.Init.AddressingMode   = I2C_ADDRESSINGMODE_7BIT;
    RTC_I2C_HANDLE.Init.DualAddressMode  = I2C_DUALADDRESS_DISABLE;
    RTC_I2C_HANDLE.Init.OwnAddress2      = 0;
    RTC_I2C_HANDLE.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
    RTC_I2C_HANDLE.Init.GeneralCallMode  = I2C_GENERALCALL_DISABLE;
    RTC_I2C_HANDLE.Init.NoStretchMode    = I2C_NOSTRETCH_DISABLE;

    if (HAL_I2C_Init(&RTC_I2C_HANDLE) != HAL_OK)
    {
        return HAL_ERROR;
    }

    if (HAL_I2CEx_ConfigAnalogFilter(&RTC_I2C_HANDLE,
                                     I2C_ANALOGFILTER_ENABLE) != HAL_OK)
    {
        return HAL_ERROR;
    }

    return HAL_I2CEx_ConfigDigitalFilter(&RTC_I2C_HANDLE, 0);
}




/* ==================== 对外 API 函数 ==================== */

/**
  * @brief  初始化 I2C2 与 DS3231MZ 基础控制寄存器
  * @retval HAL_OK 成功，其余失败（未检测到芯片/I2C 初始化失败）
  */
HAL_StatusTypeDef RTC_CLK_Config(void)
{
    HAL_StatusTypeDef ret;
    uint8_t ctrl = 0U;

    s_inited = 0U;                                  //初始化状态 == 0 -->  没有初始化

    ret = DS3231_I2C_Init();                        //初始化引脚和IIC模式
    if (ret != HAL_OK)
    {
        printf("\r\n[RTC] I2C2 init failed\r\n");
        return ret;
    }

    //三次（100ms）检查I2C设备是否已经准备就绪状态就绪
    ret = HAL_I2C_IsDeviceReady(&RTC_I2C_HANDLE, DS3231_I2C_ADDR, 3U,
                                DS3231_I2C_TIMEOUT);
    if (ret != HAL_OK)
    {
        printf("\r\n[RTC] DS3231MZ not found (addr 0xD0)\r\n");
        return ret;
    }

    /* 读-改-写控制寄存器：使能振荡器(EOSC=0)、开启中断引脚模式(INTCN=1)、
       关闭备电方波，并清除残留的闹钟中断使能以回到已知状态 */
    ret = DS3231_ReadRegs(DS3231_REG_CONTROL, &ctrl, 1U);
    if (ret != HAL_OK)
    {
        return ret;
    }
    //清零这五个位
    ctrl &= (uint8_t)(~(DS3231_CTRL_EOSC | DS3231_CTRL_BBSQW |
                        DS3231_CTRL_CONV | DS3231_CTRL_A1IE |
                        DS3231_CTRL_A2IE));
    ctrl |= DS3231_CTRL_INTCN;
    ret = DS3231_WriteRegs(DS3231_REG_CONTROL, &ctrl, 1U);
    if (ret != HAL_OK)
    {
        return ret;
    }

#if DS3231_DISABLE_32KHZ_OUT
    /* Pin 1 (32KHZ) 悬空，关闭 32.768kHz 输出以降低电池耗电 */
    ret = DS3231_ClearStatusBits(DS3231_STAT_EN32KHZ);
    if (ret != HAL_OK)
    {
        return ret;
    }
#endif

    s_alarm_flag = 0U;
    s_inited = 1U;
    return HAL_OK;
}

/**
  * @brief  检查振荡器停止标志 OSF（替代原片内 RTC 备份寄存器校验）
  * @retval 1: 首次上电/曾掉电停振/未初始化，需要重新校准时间；0: 走时正常
  */
uint8_t RTC_IsTimeLost(void)
{
    uint8_t status = 0U;

    if (s_inited == 0U)                 //RTC还未初始化
    {
        return 1U;
    }
    if (DS3231_ReadRegs(DS3231_REG_STATUS, &status, 1U) != HAL_OK)
    {
        return 1U;
    }
    // OSF 是 Status 寄存器 bit7  --> OSF == 1 RTC曾经停止过 / OSF == 0 RTC一直正常
    return ((status & DS3231_STAT_OSF) != 0U) ? 1U : 0U;
}

/**
  * @brief  一次性写入时间和日期（单次多字节 I2C 传输，满足 1s 内写完的要求）
  */
HAL_StatusTypeDef RTC_SetTimeAndDate(const DS3231_TimeTypeDef *time,
                                     const DS3231_DateTypeDef *date)
{
    uint8_t buf[7];
    HAL_StatusTypeDef ret;

    if ((time == NULL) || (date == NULL) || (s_inited == 0U))
    {
        return HAL_ERROR;
    }
    if ((DS3231_IsValidTime(time) == 0U) ||
        (DS3231_IsValidDate(date) == 0U))
    {
        return HAL_ERROR;
    }

    buf[0] = (uint8_t)(DS3231_Bin2Bcd(time->Seconds) & 0x7FU);
    buf[1] = (uint8_t)(DS3231_Bin2Bcd(time->Minutes) & 0x7FU);
    buf[2] = DS3231_EncodeHour(time->Hours, time->TimeFormat);
    buf[3] = (uint8_t)(DS3231_Bin2Bcd(date->WeekDay) & 0x07U);
    buf[4] = (uint8_t)(DS3231_Bin2Bcd(date->Date) & 0x3FU);
    buf[5] = (uint8_t)((DS3231_Bin2Bcd(date->Month) & 0x1FU) |
                       ((date->Century != 0U) ? DS3231_BIT_MONTH_CENTURY : 0U));
    buf[6] = DS3231_Bin2Bcd(date->Year);

    ret = DS3231_WriteRegs(DS3231_REG_SECONDS, buf, sizeof(buf));
    if (ret != HAL_OK)
    {
        return ret;
    }

    /* 成功写入有效时间后清除 OSF 标志 */
    return DS3231_ClearStatusBits(DS3231_STAT_OSF);
}

/**
  * @brief  使用头文件中的默认宏设置时间和日期
  */
HAL_StatusTypeDef RTC_TimeAndDate_Set(void)
{
    DS3231_TimeTypeDef time = {0};
    DS3231_DateTypeDef date = {0};

    time.TimeFormat = RTC_H12_AMorPM;
    time.Hours      = HOURS;
    time.Minutes    = MINUTES;
    time.Seconds    = SECONDS;

    date.WeekDay = WEEKDAY;
    date.Date    = DATE;
    date.Month   = MONTH;
    date.Year    = YEAR;
    date.Century = 0U;

    return RTC_SetTimeAndDate(&time, &date);
}

/**
  * @brief  一次性读取时间和日期（利用 DS3231MZ 二级缓冲防跨秒撕裂）
  */
HAL_StatusTypeDef RTC_GetTimeAndDate(DS3231_TimeTypeDef *time,
                                     DS3231_DateTypeDef *date)
{
    uint8_t buf[7];
    HAL_StatusTypeDef ret;

    if ((time == NULL) || (date == NULL) || (s_inited == 0U))
    {
        return HAL_ERROR;
    }

    ret = DS3231_ReadRegs(DS3231_REG_SECONDS, buf, sizeof(buf));
    if (ret != HAL_OK)
    {
        return ret;
    }

    time->Seconds = DS3231_Bcd2Bin((uint8_t)(buf[0] & 0x7FU));
    time->Minutes = DS3231_Bcd2Bin((uint8_t)(buf[1] & 0x7FU));
    DS3231_DecodeHour(buf[2], &time->Hours, &time->TimeFormat);

    date->WeekDay = DS3231_Bcd2Bin((uint8_t)(buf[3] & 0x07U));
    date->Date    = DS3231_Bcd2Bin((uint8_t)(buf[4] & 0x3FU));
    date->Century = ((buf[5] & DS3231_BIT_MONTH_CENTURY) != 0U) ? 1U : 0U;
    date->Month   = DS3231_Bcd2Bin((uint8_t)(buf[5] & 0x1FU));
    date->Year    = DS3231_Bcd2Bin(buf[6]);

    return HAL_OK;
}

/**
  * @brief  清除闹钟标志位，释放 INT#/SQW 引脚回高电平
  */
HAL_StatusTypeDef RTC_AlarmClearFlag(uint8_t alarm)
{
    uint8_t mask = 0U;

    if (s_inited == 0U)
    {
        return HAL_ERROR;
    }
    if (alarm == DS3231_ALARM_1)
    {
        mask = DS3231_STAT_A1F;
    }
    else if (alarm == DS3231_ALARM_2)
    {
        mask = DS3231_STAT_A2F;
    }
    else if (alarm == DS3231_ALARM_BOTH)
    {
        mask = (uint8_t)(DS3231_STAT_A1F | DS3231_STAT_A2F);
    }
    else
    {
        return HAL_ERROR;
    }

    return DS3231_ClearStatusBits(mask);
}

/**
  * @brief  使能/关闭指定闹钟的中断输出
  * @param  alarm  DS3231_ALARM_1 / DS3231_ALARM_2 / DS3231_ALARM_BOTH
  * @param  enable 0 关闭，非 0 使能（同时置 INTCN=1 选择中断输出）
  */
HAL_StatusTypeDef RTC_AlarmEnable(uint8_t alarm, uint8_t enable)
{
    if (s_inited == 0U)
    {
        return HAL_ERROR;
    }
    return DS3231_AlarmIrqEnable(alarm, enable);
}

/**
  * @brief  配置 DS3231MZ 闹钟参数及 PE9 外部中断
  * @note   内部按“关中断 -> 写闹钟寄存器 -> 清旧标志 -> 配 EXTI/NVIC
  *         -> 开中断”的顺序执行，避免旧闹钟标志导致漏触发或误触发
  */
HAL_StatusTypeDef RTC_SetAlarm(const DS3231_AlarmTypeDef *alarm)
{
    HAL_StatusTypeDef ret;
    GPIO_InitTypeDef gpio = {0};
    uint8_t day_date_reg = 0U;

    if ((alarm == NULL) || (s_inited == 0U))
    {
        return HAL_ERROR;
    }
    if ((alarm->Alarm != DS3231_ALARM_1) &&
        (alarm->Alarm != DS3231_ALARM_2))
    {
        return HAL_ERROR;
    }
    if (DS3231_IsValidTime(&alarm->AlarmTime) == 0U)
    {
        return HAL_ERROR;
    }
    if ((alarm->DateWeekDaySel != DS3231_ALARM_DATE) &&
        (alarm->DateWeekDaySel != DS3231_ALARM_WEEKDAY))
    {
        return HAL_ERROR;
    }
    if ((alarm->DateWeekDaySel == DS3231_ALARM_WEEKDAY) &&
        ((alarm->DateWeekDay < 1U) || (alarm->DateWeekDay > 7U)))
    {
        return HAL_ERROR;
    }
    if ((alarm->DateWeekDaySel == DS3231_ALARM_DATE) &&
        ((alarm->DateWeekDay < 1U) || (alarm->DateWeekDay > 31U)))
    {
        return HAL_ERROR;
    }

    if (alarm->DateWeekDaySel == DS3231_ALARM_WEEKDAY)
    {
        day_date_reg = (uint8_t)(DS3231_BIT_DYDT |
                       (DS3231_Bin2Bcd(alarm->DateWeekDay) & 0x0FU));
    }
    else
    {
        day_date_reg = (uint8_t)(DS3231_Bin2Bcd(alarm->DateWeekDay) & 0x3FU);
    }

    /* 配置期间先关该闹钟中断，防止写寄存器过程中旧配置触发 */
    ret = DS3231_AlarmIrqEnable(alarm->Alarm, 0U);
    if (ret != HAL_OK)
    {
        return ret;
    }

    if (alarm->Alarm == DS3231_ALARM_1)
    {
        uint8_t buf[4];
        uint8_t m1 = 0U;
        uint8_t m2 = 0U;
        uint8_t m3 = 0U;
        uint8_t m4 = 0U;

        switch (alarm->AlarmMask)
        {
            case DS3231_A1_EVERY_SEC:
                m1 = 1U; m2 = 1U; m3 = 1U; m4 = 1U;
                break;
            case DS3231_A1_MATCH_SEC:
                m1 = 0U; m2 = 1U; m3 = 1U; m4 = 1U;
                break;
            case DS3231_A1_MATCH_MIN_SEC:
                m1 = 0U; m2 = 0U; m3 = 1U; m4 = 1U;
                break;
            case DS3231_A1_MATCH_HMS:
                m1 = 0U; m2 = 0U; m3 = 0U; m4 = 1U;
                break;
            case DS3231_A1_MATCH_DHMS:
                m1 = 0U; m2 = 0U; m3 = 0U; m4 = 0U;
                break;
            default:
                return HAL_ERROR;
        }

        buf[0] = (uint8_t)((DS3231_Bin2Bcd(alarm->AlarmTime.Seconds) &
                            0x7FU) |
                           (m1 ? DS3231_BIT_ALARM_MASK : 0U));
        buf[1] = (uint8_t)((DS3231_Bin2Bcd(alarm->AlarmTime.Minutes) &
                            0x7FU) |
                           (m2 ? DS3231_BIT_ALARM_MASK : 0U));
        buf[2] = (uint8_t)(DS3231_EncodeHour(alarm->AlarmTime.Hours,
                                             alarm->AlarmTime.TimeFormat) |
                           (m3 ? DS3231_BIT_ALARM_MASK : 0U));
        buf[3] = (uint8_t)(day_date_reg |
                           (m4 ? DS3231_BIT_ALARM_MASK : 0U));

        ret = DS3231_WriteRegs(DS3231_REG_ALARM1_SEC, buf, sizeof(buf));
        if (ret != HAL_OK)
        {
            return ret;
        }
    }
    else
    {
        uint8_t buf[3];
        uint8_t m2 = 0U;
        uint8_t m3 = 0U;
        uint8_t m4 = 0U;

        switch (alarm->AlarmMask)
        {
            case DS3231_A2_EVERY_MIN:
                m2 = 1U; m3 = 1U; m4 = 1U;
                break;
            case DS3231_A2_MATCH_MIN:
                m2 = 0U; m3 = 1U; m4 = 1U;
                break;
            case DS3231_A2_MATCH_HM:
                m2 = 0U; m3 = 0U; m4 = 1U;
                break;
            case DS3231_A2_MATCH_DHM:
                m2 = 0U; m3 = 0U; m4 = 0U;
                break;
            default:
                return HAL_ERROR;
        }

        buf[0] = (uint8_t)((DS3231_Bin2Bcd(alarm->AlarmTime.Minutes) &
                            0x7FU) |
                           (m2 ? DS3231_BIT_ALARM_MASK : 0U));
        buf[1] = (uint8_t)(DS3231_EncodeHour(alarm->AlarmTime.Hours,
                                             alarm->AlarmTime.TimeFormat) |
                           (m3 ? DS3231_BIT_ALARM_MASK : 0U));
        buf[2] = (uint8_t)(day_date_reg |
                           (m4 ? DS3231_BIT_ALARM_MASK : 0U));

        ret = DS3231_WriteRegs(DS3231_REG_ALARM2_MIN, buf, sizeof(buf));
        if (ret != HAL_OK)
        {
            return ret;
        }
    }

    /* 先清除历史闹钟标志，确保 INT#/SQW 先回到高电平再开下降沿中断 */
    ret = RTC_AlarmClearFlag(alarm->Alarm);
    if (ret != HAL_OK)
    {
        return ret;
    }

    /* 配置 PE9/RTC_INT 为下降沿外部中断（板载 R209 已提供 10K 上拉） */
    RTC_INT_GPIO_CLK_EN();
    __HAL_RCC_SYSCFG_CLK_ENABLE();

    gpio.Pin   = RTC_INT_PIN;
    gpio.Mode  = GPIO_MODE_IT_FALLING;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(RTC_INT_GPIO_PORT, &gpio);

    __HAL_GPIO_EXTI_CLEAR_IT(RTC_INT_PIN);
    HAL_NVIC_ClearPendingIRQ(RTC_INT_EXTI_IRQn);
    HAL_NVIC_SetPriority(RTC_INT_EXTI_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(RTC_INT_EXTI_IRQn);

    /* EXTI 就绪后再打开 DS3231 闹钟中断，避免首个下降沿丢失 */
    return DS3231_AlarmIrqEnable(alarm->Alarm, 1U);
}

/**
  * @brief  使用头文件默认宏配置闹钟
  */
HAL_StatusTypeDef RTC_AlarmSet(void)
{
    DS3231_AlarmTypeDef alarm = {0};

    alarm.Alarm                = RTC_Alarm_X;
    alarm.AlarmMask            = ALARM_MASK;
    alarm.DateWeekDaySel       = ALARM_DATE_WEEKDAY_SEL;
    alarm.DateWeekDay          = ALARM_DATE_WEEKDAY;
    alarm.AlarmTime.TimeFormat = RTC_H12_AMorPM;
    alarm.AlarmTime.Hours      = ALARM_HOURS;
    alarm.AlarmTime.Minutes    = ALARM_MINUTES;
    alarm.AlarmTime.Seconds    = ALARM_SECONDS;

    return RTC_SetAlarm(&alarm);
}

/**
  * @brief  读取 DS3231MZ 片内温度传感器（分辨率 0.25℃，VCC 下每秒自动更新）
  */
HAL_StatusTypeDef RTC_ReadTemperature(float *temp_c)
{
    uint8_t buf[2];
    HAL_StatusTypeDef ret;

    if ((temp_c == NULL) || (s_inited == 0U))
    {
        return HAL_ERROR;
    }

    //读取温度寄存器起始地址 -->  buf长度字节  -->  写入buf数组
    ret = DS3231_ReadRegs(DS3231_REG_TEMP_MSB, buf, sizeof(buf));
    if (ret != HAL_OK)
    {
        return ret;
    }

    /* buf[0] 为有符号整数部分，buf[1] 高两位为 0.25℃ 小数部分 */
    int16_t whole = (int16_t)(int8_t)buf[0];
    int16_t frac  = (int16_t)((buf[1] >> 6) & 0x03U);
    *temp_c = (float)whole + ((float)frac * 0.25f);

    return HAL_OK;
}

/**
  * @brief  PE9 外部中断业务回调（ISR 上下文，禁止加锁/休眠/printf）
  */
void RTC_INT_IRQCallback(void)
{
    s_alarm_flag = 1U;
}

/**
  * @brief  取出并清除闹钟事件标志
  * @retval 1: 自上电/上次取标志后有闹钟中断；0: 无
  */
uint8_t RTC_AlarmTakeFlag(void)
{
    uint8_t flag;

    TX_INTERRUPT_SAVE_AREA
    //读取闹钟标志位然后清零
    TX_DISABLE
    flag = s_alarm_flag;
    s_alarm_flag = 0U;
    TX_RESTORE

    return flag;
}

/**
  * @brief  EXTI9_5 中断入口
  * @note   若后续有 GPIO5~8 共用该向量，需在此合并处理其他 EXTI 线
  */
void EXTI9_5_IRQHandler(void)
{
    if (__HAL_GPIO_EXTI_GET_IT(RTC_INT_PIN) != 0U)
    {
        __HAL_GPIO_EXTI_CLEAR_IT(RTC_INT_PIN);  //及时清除中断标志位
        RTC_INT_IRQCallback();  
    }
}

/**
  * @brief  DS3231MZ 驱动自测：初始化/读写回读/走时/温度/闹钟中断
  * @retval 1 全部通过，0 任一项失败
  * @note   使用 tx_thread_sleep 等待走时与闹钟，必须在 ThreadX 线程上下文调用；
  *         测试会写入固定时间 2026-12-26 18:30:00 并保持运行。
  */
uint8_t RTC_Test(void)
{
    DS3231_TimeTypeDef t0 = {0};
    DS3231_TimeTypeDef t1 = {0};
    DS3231_DateTypeDef d0 = {0};
    DS3231_DateTypeDef d1 = {0};
    DS3231_AlarmTypeDef alarm = {0};
    HAL_StatusTypeDef st;
    float temp_c = 0.0f;
    uint8_t fired = 0U;
    uint32_t wait_ms;
    uint32_t sec0;
    uint32_t sec1;
    uint32_t diff;

    printf("\r\n[RTC_TEST] start\r\n");

    /* ---------- 1. 初始化并确认芯片在线 ---------- */
    st = RTC_CLK_Config();
    if (st != HAL_OK)
    {
        printf("[RTC_TEST] init FAIL: %d\r\n", (int)st);
        return 0U;
    }
    printf("[RTC_TEST] init OK, OSF=%u\r\n", (unsigned)RTC_IsTimeLost());

    /* ---------- 2. 写入固定时间并回读校验 ---------- */
    t0.TimeFormat = DS3231_HOURFORMAT_24;
    t0.Hours      = 18U;
    t0.Minutes    = 30U;
    t0.Seconds    = 0U;
    d0.WeekDay    = 6U;
    d0.Date       = 26U;
    d0.Month      = 12U;
    d0.Year       = 26U;
    d0.Century    = 0U;

    st = RTC_SetTimeAndDate(&t0, &d0);      //使用默认值配置
    if (st != HAL_OK)
    {
        printf("[RTC_TEST] SetTimeAndDate FAIL: %d\r\n", (int)st);
        return 0U;
    }

    st = RTC_GetTimeAndDate(&t1, &d1);      //使用设定值获取
    if (st != HAL_OK)
    {
        printf("[RTC_TEST] GetTimeAndDate FAIL: %d\r\n", (int)st);
        return 0U;
    }
    printf("[RTC_TEST] set 20%02u-%02u-%02u Weekday=%u %02u:%02u:%02u\r\n",
           (unsigned)d1.Year, (unsigned)d1.Month, (unsigned)d1.Date,
           (unsigned)d1.WeekDay, (unsigned)t1.Hours, (unsigned)t1.Minutes,
           (unsigned)t1.Seconds);

    if (RTC_IsTimeLost() != 0U)
    {
        printf("[RTC_TEST] OSF still set after write\r\n");
        return 0U;
    }

    //比较两者(回读测试)
    if ((t1.Hours != t0.Hours) || (t1.Minutes != t0.Minutes) ||
        (t1.Seconds != t0.Seconds) || (d1.Year != d0.Year) ||
        (d1.Month != d0.Month) || (d1.Date != d0.Date) ||
        (d1.WeekDay != d0.WeekDay))
    {
        printf("[RTC_TEST] readback mismatch\r\n");
        return 0U;
    }
    printf("[RTC_TEST] readback OK\r\n");

    /* ---------- 3. 等待 2s，验证走时 ---------- */
    sec0 = (((uint32_t)t1.Hours * 60U) + t1.Minutes) * 60U + t1.Seconds;    //将当前时间转换成秒sec0
    tx_thread_sleep(2000u);                                    //延时2s

    st = RTC_GetTimeAndDate(&t1, &d1);                          //再次获取时间日期
    if (st != HAL_OK)
    {
        printf("[RTC_TEST] GetTimeAndDate(tick) FAIL: %d\r\n", (int)st);
        return 0U;
    }
    sec1 = (((uint32_t)t1.Hours * 60U) + t1.Minutes) * 60U + t1.Seconds;    //延时两秒后的日期转换成秒sec1
    diff = (sec1 + 86400U - sec0) % 86400U;                                 //给差值加一个"一天"的偏移，保证结果非负。(防止回绕)
    /* delta == 2 -->  走时正常 */
    printf("[RTC_TEST] after 2s: %02u:%02u:%02u delta=%lu s\r\n",
           (unsigned)t1.Hours, (unsigned)t1.Minutes, (unsigned)t1.Seconds,
           (unsigned long)diff);
    if ((diff < 1U) || (diff > 5U))
    {
        printf("[RTC_TEST] tick check FAIL\r\n");
        return 0U;
    }
    printf("[RTC_TEST] tick OK\r\n");

    /* ---------- 4. 温度读取 ---------- */
    st = RTC_ReadTemperature(&temp_c);
    if (st != HAL_OK)
    {
        printf("[RTC_TEST] ReadTemperature FAIL: %d\r\n", (int)st);
        return 0U;
    }
    {
        //把浮点温度值按 ±DDD.ddd ℃ 格式打印出来
        int32_t milli = (int32_t)(temp_c * 1000.0f);
        long abs_m = (milli < 0) ? -(long)milli : (long)milli;
        printf("[RTC_TEST] temp=%s%ld.%03ld C\r\n",
               (milli < 0) ? "-" : "", abs_m / 1000L, abs_m % 1000L);
    }
    if ((temp_c < -40.0f) || (temp_c > 85.0f))
    {
        printf("[RTC_TEST] temperature out of range\r\n");
        return 0U;
    }
    printf("[RTC_TEST] temp OK\r\n");

    /* ---------- 5. 闹钟 1 每秒触发，验证 PE9 EXTI 中断 ---------- */
    alarm.Alarm                = DS3231_ALARM_1;
    alarm.AlarmMask            = DS3231_A1_EVERY_SEC;
    alarm.DateWeekDaySel       = DS3231_ALARM_DATE;
    alarm.DateWeekDay          = 1U;
    alarm.AlarmTime.TimeFormat = DS3231_HOURFORMAT_24;
    alarm.AlarmTime.Hours      = 0U;
    alarm.AlarmTime.Minutes    = 0U;
    alarm.AlarmTime.Seconds    = 0U;

    (void)RTC_AlarmTakeFlag();

    st = RTC_SetAlarm(&alarm);
    if (st == HAL_OK)
    {
        for (wait_ms = 0U; wait_ms < 3000U; wait_ms += 10U)
        {
            if (RTC_AlarmTakeFlag() != 0U)
            {
                fired = 1U;
                break;
            }
            tx_thread_sleep(10u);
        }
    }
    else
    {
        printf("[RTC_TEST] SetAlarm FAIL: %d\r\n", (int)st);
    }

    /* 无论成功失败都关闭闹钟中断并清理挂起，避免测试后持续进中断 */
    (void)RTC_AlarmEnable(DS3231_ALARM_1, 0U);
    (void)RTC_AlarmClearFlag(DS3231_ALARM_1);
    __HAL_GPIO_EXTI_CLEAR_IT(RTC_INT_PIN);
    HAL_NVIC_ClearPendingIRQ(RTC_INT_EXTI_IRQn);
    HAL_NVIC_DisableIRQ(RTC_INT_EXTI_IRQn);
    (void)RTC_AlarmTakeFlag();

    if (fired == 0U)
    {
        printf("[RTC_TEST] alarm IRQ timeout\r\n");
        return 0U;
    }
    //DS3231 的 INT/SQW 引脚是开漏、低电平有效的：闹钟触发时把 A1F 置 1 并拉低引脚；只有 A1F 被清掉后引脚才释放回高电平（外部上拉）。
    if (HAL_GPIO_ReadPin(RTC_INT_GPIO_PORT, RTC_INT_PIN) != GPIO_PIN_SET)
    {
        printf("[RTC_TEST] INT# still low after clear\r\n");
        return 0U;
    }
    printf("[RTC_TEST] alarm IRQ OK\r\n");

    printf("[RTC_TEST] PASS\r\n\r\n");
    return 1U;
}
