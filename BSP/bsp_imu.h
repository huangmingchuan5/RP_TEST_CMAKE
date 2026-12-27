#ifndef __BSP_IMU_H
#define __BSP_IMU_H

#include "stm32l4xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * LSM6DSV32X (U501) 硬件连接（按原理图）：
 *   供电 VDD(pin8) / VDD_IO(pin5) : +3V3_UNI，由 PB2 控制（低电平导通，R501 10k 把 CS 上拉到 +3V3_UNI）
 *   SPI 接口（4 线 SPI，SPI mode 3，MSB first，最大 10MHz）：
 *     CS  (pin12) -> PA4  (SPI1_NSS 网络，外部 10k 上拉，软件 GPIO 控制)
 *     SCLK (pin13) -> PA1  (SPI1_SCK,  AF5)
 *     SDI (pin14) -> PA7  (SPI1_MOSI, AF5)
 *     SDO (pin1 ) -> PA6  (SPI1_MISO, AF5)
 *   中断：
 *     INT1(pin4) -> PD11, INT2(pin9) -> PD12（预留，当前测试使用轮询 STATUS_REG）
 *
 * 芯片要点（DS13511 Rev 2）：
 *   - WHO_AM_I(0x0F) = 0x70
 *   - SPI 读地址字节 = reg | 0x80，写地址字节 = reg & 0x7F；IF_INC=1 时连续地址自增
 *   - 加速度量程只有 ±4/±8/±16/±32 g（无 ±2g），FS_XL 在 CTRL8(0x17) bits[1:0]
 *   - 陀螺仪 FS_G 在 CTRL6(0x15) bits[3:0]：0x0=125dps,0x1=250dps,0x2=500dps,0x3=1000dps,0x4=2000dps,0xC=4000dps
 */

//CS    -->     PA4
#define IMU_CS_GPIO_PORT          GPIOA
#define IMU_CS_PIN                GPIO_PIN_4
//SCK   -->     PA1
#define IMU_SCK_GPIO_PORT         GPIOA
#define IMU_SCK_PIN               GPIO_PIN_1

//MISO  -->     PA6
#define IMU_MISO_GPIO_PORT        GPIOA
#define IMU_MISO_PIN              GPIO_PIN_6

//MOSI  -->     PA7
#define IMU_MOSI_GPIO_PORT        GPIOA
#define IMU_MOSI_PIN              GPIO_PIN_7

//复用
#define IMU_SPI_AF                GPIO_AF5_SPI1

//Interrupt1
#define IMU_INT1_GPIO_PORT        GPIOD
#define IMU_INT1_PIN              GPIO_PIN_11

//Interrupt2
#define IMU_INT2_GPIO_PORT        GPIOD
#define IMU_INT2_PIN              GPIO_PIN_12

/* 3V3_UNI 电源开关：PB2 低电平导通 */
#define IMU_PWR_GPIO_PORT         GPIOB
#define IMU_PWR_PIN               GPIO_PIN_2

/* 默认运行配置（IMU_Init 配置完成后）：XL=±4g @120Hz HP，GY=±2000dps @120Hz HP */
#define IMU_DEFAULT_FS_XL_CODE    0x00u     /* 0:±4g, 1:±8g, 2:±16g, 3:±32g */
#define IMU_DEFAULT_FS_G_CODE     0x04u     /* 0x4:±2000dps */

typedef struct
{
    /* 原始 LSB 值（小端 16 位有符号） */
    int16_t ax_raw, ay_raw, az_raw;
    int16_t gx_raw, gy_raw, gz_raw;
    int16_t temp_raw;

    /* 物理量 */
    float ax_g, ay_g, az_g;       /* 加速度，单位 g */
    float gx_dps, gy_dps, gz_dps; /* 角速度，单位 dps (°/s) */
    float temp_c;                 /* 芯片温度，单位 °C（25°C 时典型输出 0 LSB） */
} IMU_Data_t;

typedef struct
{
    uint8_t  xl_pass;             /* 1=加速度自测通过, 0=超限 */
    uint8_t  gy_pass;             /* 1=陀螺仪自测通过, 0=超限 */
    float    xl_dmg[3];           /* 加速度自测前后差值绝对值，单位 mg（判据 50 ~ 1700 mg） */
    float    gy_ddps[3];          /* 陀螺仪自测前后差值绝对值，单位 dps（±2000dps 判据 150 ~ 700 dps） */
} IMU_SelfTest_t;

/* 诊断信息，便于串口或 SWD 观察：
 * [0]=WHO_AM_I [1]=最后一次总线HAL状态 [2]=SPI ErrorCode
 * [3]=CTRL1 [4]=CTRL2 [5]=CTRL3 [6]=CTRL6 [7]=CTRL8 */
extern volatile uint32_t g_imu_diag[8];

/* 初始化 3V3_UNI 供电、SPI1(PA1/PA6/PA7)+CS(PA4) 和芯片配置（±4g/±2000dps @120Hz） */
HAL_StatusTypeDef IMU_Init(void);

/* 底层寄存器读写（SPI 地址最高位自动处理；要求 len 1~64，IF_INC 已开启） */
HAL_StatusTypeDef IMU_ReadReg(uint8_t reg, uint8_t *buf, uint16_t len);
HAL_StatusTypeDef IMU_WriteReg(uint8_t reg, const uint8_t *buf, uint16_t len);

HAL_StatusTypeDef IMU_GetWhoAmI(uint8_t *id);

/* 一次性读取温度+三轴角速度+三轴加速度（0x20 起连读 14 字节）并按当前量程换算 */
HAL_StatusTypeDef IMU_ReadData(IMU_Data_t *out);

/*
 * 芯片内置自测（流程对齐 ST 官方 lsm6dsv32x_self_test.c）：
 *   XL: ODR=60Hz, ±4g, ST_NEGATIVE, 判据 |Δ| = 50~1700 mg
 *   GY: ODR=240Hz, ±2000dps, ST_POSITIVE, 判据 |Δ| = 150~700 dps
 * 注意：自测全程约 2 秒，期间必须保持板子静止（无需特定朝向）！
 * 返回值：HAL_OK=通信流程完成，结果看 res->xl_pass / res->gy_pass；其它为总线/超时错误。
 * 结束后会自动恢复到 IMU_Init 的默认运行配置（120Hz HP）。
 */
HAL_StatusTypeDef IMU_SelfTest(IMU_SelfTest_t *res);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_IMU_H */
