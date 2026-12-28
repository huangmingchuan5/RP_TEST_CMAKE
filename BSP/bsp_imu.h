/**
 * @file    bsp_imu.h
 * @brief   LSM6DSV32X (U501) 6 轴 IMU 驱动接口（STM32L431VCTx / 4 线 SPI1）
 *
 * 原理图连接：
 *   CS   -> PA4   软件 GPIO 控制，R501 10k 上拉到 +3V3_UNI
 *   SCK  -> PA1   SPI1_SCK  (AF5)
 *   MISO -> PA6   SPI1_MISO (AF5)
 *   MOSI -> PA7   SPI1_MOSI (AF5)
 *   INT1 -> PD11，INT2 -> PD12
 *   VDD(pin8)/VDD_IO(pin5) -> +3V3_UNI（PB2 低电平导通）
 *   SDx/SCx 接地，SDO_Aux/OCS_Aux 悬空
 *
 * 默认配置：XL ±4g @120Hz 高性能；GY ±2000dps @120Hz 高性能
 * SPI：Mode 3，MSB first，PCLK2(80MHz)/32 = 2.5MHz（手册上限 10MHz）
 */
#ifndef BSP_IMU_H
#define BSP_IMU_H

#include "stm32l4xx_hal.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define IMU_CS_GPIO_PORT          GPIOA
#define IMU_CS_PIN                GPIO_PIN_4

#define IMU_SCK_GPIO_PORT         GPIOA
#define IMU_SCK_PIN               GPIO_PIN_1

#define IMU_MISO_GPIO_PORT        GPIOA
#define IMU_MISO_PIN              GPIO_PIN_6

#define IMU_MOSI_GPIO_PORT        GPIOA
#define IMU_MOSI_PIN              GPIO_PIN_7

#define IMU_SPI_AF                GPIO_AF5_SPI1

#define IMU_INT1_GPIO_PORT        GPIOD
#define IMU_INT1_PIN              GPIO_PIN_11

#define IMU_INT2_GPIO_PORT        GPIOD
#define IMU_INT2_PIN              GPIO_PIN_12

typedef struct
{
    /* 原始值（16 位有符号，小端） */
    int16_t ax_raw, ay_raw, az_raw;
    int16_t gx_raw, gy_raw, gz_raw;
    int16_t temp_raw;

    /* 物理量 */
    float   ax_g, ay_g, az_g;        /* 加速度，单位 g（±4g：0.122 mg/LSB） */
    float   gx_dps, gy_dps, gz_dps;  /* 角速度，单位 dps（±2000dps：70 mdps/LSB） */
    float   temp_c;                  /* 温度：25°C + raw / 256 */
} IMU_Data_t;

typedef struct
{
    uint8_t xl_pass;                 /* 1=加速度自测通过 */
    uint8_t gy_pass;                 /* 1=陀螺仪自测通过 */
    float   xl_dmg[3];               /* 自测前后差值，mg（判据 50~1700 mg） */
    float   gy_ddps[3];              /* 自测前后差值，dps（判据 150~700 dps） */
} IMU_SelfTest_t;

/* 诊断信息：[0]=WHO_AM_I [1]=最近 HAL 状态 [2]=SPI ErrorCode
 *           [3]=CTRL1 [4]=CTRL2 [5]=CTRL3 [6]=CTRL6 [7]=CTRL8 */
extern volatile uint32_t g_imu_diag[8];

/* 初始化：PB2 供电、GPIO/SPI1、软复位及默认配置（XL ±4g / GY ±2000dps @120Hz HP） */
HAL_StatusTypeDef IMU_Init(void);

/* 底层寄存器读写（SPI 读写位自动处理；len 1~32，IF_INC 已开启） */
HAL_StatusTypeDef IMU_ReadReg(uint8_t reg, uint8_t *buf, uint16_t len);
HAL_StatusTypeDef IMU_WriteReg(uint8_t reg, const uint8_t *buf, uint16_t len);

HAL_StatusTypeDef IMU_GetWhoAmI(uint8_t *id);

/* 连读 0x20~0x2D 共 14 字节（温度 + 陀螺 + 加速度）并按默认量程换算 */
HAL_StatusTypeDef IMU_ReadData(IMU_Data_t *out);

/*
 * 芯片内置自测（ST 官方 lsm6dsv32x_self_test.c 流程，需先调用 IMU_Init）：
 *   XL: 60Hz, ±4g, ST_NEGATIVE, 判据 |Δ| = 50~1700 mg
 *   GY: 240Hz, ±2000dps, ST_POSITIVE, 判据 |Δ| = 150~700 dps
 * 全程约 1s，板子必须保持静止；结束后自动恢复默认配置。
 * 返回 HAL_OK 表示流程完成，结果看 res->xl_pass / res->gy_pass。
 */
HAL_StatusTypeDef IMU_SelfTest(IMU_SelfTest_t *res);

/* 上电快速测试：初始化 + WHO_AM_I + 20 帧采样 + 静止合理性检查，PASS 返回 1 */
uint8_t IMU_Test(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_IMU_H */
