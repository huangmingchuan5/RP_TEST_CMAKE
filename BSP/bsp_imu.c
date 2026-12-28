/**
 * @file    bsp_imu.c
 * @brief   LSM6DSV32X (U501) 驱动 —— 4 线 SPI1，自包含 GPIO/SPI 初始化
 *
 * 原理图：PA4=CS(软件控制, R501 10k 上拉)，PA1=SCK，PA6=MISO(SDO)，PA7=MOSI(SDA)
 *         PD11=INT1，PD12=INT2；VDD/VDD_IO=+3V3_UNI（PB2 低电平导通）
 *
 * SPI：Mode 3，MSB first，PCLK2(80MHz)/32 = 2.5MHz（手册上限 10MHz）
 * 读帧：CS↓ -> 发地址[reg|0x80] -> 收 N 字节 -> CS↑（IF_INC=1 地址自增）
 * 写帧：CS↓ -> 发地址[reg&0x7F] -> 发 N 字节 -> CS↑
 */
#include "includes.h"

/* 寄存器地址 */
#define LSM6_IF_CFG          0x03u
#define LSM6_INT1_CTRL       0x0Du
#define LSM6_INT2_CTRL       0x0Eu
#define LSM6_WHO_AM_I        0x0Fu
#define LSM6_CTRL1           0x10u
#define LSM6_CTRL2           0x11u
#define LSM6_CTRL3           0x12u
#define LSM6_CTRL6           0x15u
#define LSM6_CTRL7           0x16u
#define LSM6_CTRL8           0x17u
#define LSM6_CTRL9           0x18u
#define LSM6_CTRL10          0x19u
#define LSM6_STATUS_REG      0x1Eu
#define LSM6_OUT_TEMP_L      0x20u
#define LSM6_OUTX_L_G        0x22u
#define LSM6_OUTX_L_A        0x28u

/* 常用配置值（LSM6DSV32X，DS13511 Rev 2） */
#define LSM6_ID                  0x70u
#define LSM6_IF_CFG_SPI4W        0x01u   /* I2C_I3C_disable=1，4 线 SPI */
#define LSM6_CTRL3_BDU_IFINC     0x44u   /* BDU=1，IF_INC=1 */
#define LSM6_CTRL3_SW_RESET      0x01u
#define LSM6_CTRL8_FS4G          0x04u   /* bit2 必须为 1，FS_XL=00(±4g) */
#define LSM6_CTRL6_FS2000        0x04u   /* LPF1_G_BW=000，FS_G=0100(±2000dps) */
#define LSM6_CTRL1_120HZ_HP      0x06u   /* OP_MODE_XL=000，ODR=120Hz */
#define LSM6_CTRL2_120HZ_HP      0x06u   /* OP_MODE_G=000，ODR=120Hz */
#define LSM6_INT_DRDY_XL         0x01u
#define LSM6_INT_DRDY_G          0x02u
#define LSM6_STATUS_XLDA_GDA     0x03u
#define LSM6_CTRL10_ST_XL_MSK    0x03u
#define LSM6_CTRL10_ST_G_MSK     0x0Cu

#define IMU_XL_MG_PER_LSB        0.122f  /* ±4g：0.122 mg/LSB */
#define IMU_GY_MDPS_PER_LSB      70.0f   /* ±2000dps：70 mdps/LSB */

#define IMU_XFER_MAX             32u
#define IMU_SPI_TIMEOUT_MS       100u
#define IMU_ST_SAMPLES           5u

static SPI_HandleTypeDef s_hspi1;
volatile uint32_t g_imu_diag[8];

static void IMU_CS_Low(void)
{
    HAL_GPIO_WritePin(IMU_CS_GPIO_PORT, IMU_CS_PIN, GPIO_PIN_RESET);
    for (volatile int i = 0; i < 20; i++) { __NOP(); }
}

static void IMU_CS_High(void)
{
    for (volatile int i = 0; i < 20; i++) { __NOP(); }
    HAL_GPIO_WritePin(IMU_CS_GPIO_PORT, IMU_CS_PIN, GPIO_PIN_SET);
}

/* PB2 供电、CS/SCK/MISO/MOSI/INT 引脚配置 */
static void IMU_GPIO_Init(void)
{
    GPIO_InitTypeDef g = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_SPI1_CLK_ENABLE();

    /* 先把 CS 拉高，再切换其它引脚到复用，避免初始化期间误选中 */
    HAL_GPIO_WritePin(IMU_CS_GPIO_PORT, IMU_CS_PIN, GPIO_PIN_SET);
    g.Pin   = IMU_CS_PIN;
    g.Mode  = GPIO_MODE_OUTPUT_PP;
    g.Pull  = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(IMU_CS_GPIO_PORT, &g);

    /* PA1/PA6/PA7 -> SPI1 AF5 */
    g.Pin       = IMU_SCK_PIN | IMU_MISO_PIN | IMU_MOSI_PIN;
    g.Mode      = GPIO_MODE_AF_PP;
    g.Pull      = GPIO_NOPULL;
    g.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = IMU_SPI_AF;
    HAL_GPIO_Init(GPIOA, &g);

    /* INT1/INT2 输入（默认高有效推挽输出，下拉避免悬空误判） */
    g.Pin  = IMU_INT1_PIN;
    g.Mode = GPIO_MODE_INPUT;
    g.Pull = GPIO_PULLDOWN;
    HAL_GPIO_Init(IMU_INT1_GPIO_PORT, &g);
    g.Pin  = IMU_INT2_PIN;
    HAL_GPIO_Init(IMU_INT2_GPIO_PORT, &g);
}

static HAL_StatusTypeDef IMU_SPI_Init(void)
{
    s_hspi1.Instance               = SPI1;   /* 必须先赋值，后面才能操作 SPI1 寄存器 */
    __HAL_SPI_DISABLE(&s_hspi1);
    s_hspi1.Init.Mode              = SPI_MODE_MASTER;
    s_hspi1.Init.Direction         = SPI_DIRECTION_2LINES;
    s_hspi1.Init.DataSize          = SPI_DATASIZE_8BIT;
    s_hspi1.Init.CLKPolarity       = SPI_POLARITY_HIGH;   /* Mode 3 */
    s_hspi1.Init.CLKPhase          = SPI_PHASE_2EDGE;
    s_hspi1.Init.NSS               = SPI_NSS_SOFT;
    s_hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_32;
    s_hspi1.Init.FirstBit          = SPI_FIRSTBIT_MSB;
    s_hspi1.Init.TIMode            = SPI_TIMODE_DISABLE;
    s_hspi1.Init.CRCCalculation    = SPI_CRCCALCULATION_DISABLE;
    s_hspi1.Init.CRCPolynomial     = 7u;
    s_hspi1.Init.CRCLength         = SPI_CRC_LENGTH_DATASIZE;
    s_hspi1.Init.NSSPMode          = SPI_NSS_PULSE_DISABLE;

    if (HAL_SPI_Init(&s_hspi1) != HAL_OK)
    {
        g_imu_diag[1] = (uint32_t)HAL_SPI_GetState(&s_hspi1);
        g_imu_diag[2] = HAL_SPI_GetError(&s_hspi1);
        return HAL_ERROR;
    }
    return HAL_OK;
}

HAL_StatusTypeDef IMU_WriteReg(uint8_t reg, const uint8_t *buf, uint16_t len)
{
    uint8_t addr = (uint8_t)(reg & 0x7Fu);
    HAL_StatusTypeDef st;

    if ((buf == NULL) || (len == 0u) || (len > IMU_XFER_MAX))
    {
        return HAL_ERROR;
    }

    IMU_CS_Low();
    st = HAL_SPI_Transmit(&s_hspi1, &addr, 1u, IMU_SPI_TIMEOUT_MS);
    if (st == HAL_OK)
    {
        st = HAL_SPI_Transmit(&s_hspi1, (uint8_t *)buf, len, IMU_SPI_TIMEOUT_MS);
    }
    IMU_CS_High();

    g_imu_diag[1] = (uint32_t)st;
    g_imu_diag[2] = HAL_SPI_GetError(&s_hspi1);
    return st;
}

/* 一帧内完成「发读地址 + 收数据」，避免 CS 保持低期间两次 HAL 调用间的时钟间隙 */
HAL_StatusTypeDef IMU_ReadReg(uint8_t reg, uint8_t *buf, uint16_t len)
{
    uint8_t tx[IMU_XFER_MAX + 1u];
    uint8_t rx[IMU_XFER_MAX + 1u];
    HAL_StatusTypeDef st;

    if ((buf == NULL) || (len == 0u) || (len > IMU_XFER_MAX))
    {
        return HAL_ERROR;
    }
    tx[0] = (uint8_t)(reg | 0x80u);
    memset(&tx[1], 0xFFu, len);

    IMU_CS_Low();
    st = HAL_SPI_TransmitReceive(&s_hspi1, tx, rx,
                                 (uint16_t)(len + 1u), IMU_SPI_TIMEOUT_MS);
    IMU_CS_High();

    if (st == HAL_OK)
    {
        memcpy(buf, &rx[1], len);   /* rx[0] 是地址周期时的哑字节 */
    }
    g_imu_diag[1] = (uint32_t)st;
    g_imu_diag[2] = HAL_SPI_GetError(&s_hspi1);
    return st;
}

HAL_StatusTypeDef IMU_GetWhoAmI(uint8_t *id)
{
    return IMU_ReadReg(LSM6_WHO_AM_I, id, 1u);
}

/* 软复位 + BDU/IF_INC + 4 线 SPI 接口配置，复位后 XL/GY 均处于 power-down */
static HAL_StatusTypeDef IMU_Reset(void)
{
    HAL_StatusTypeDef st;
    uint8_t c3 = 0, v = 0;
    uint32_t i;

    st = IMU_WriteReg(LSM6_CTRL3, &(uint8_t){LSM6_CTRL3_SW_RESET}, 1u);
    if (st != HAL_OK) return st;

    for (i = 0; i < 30u; i++)
    {
        HAL_Delay(1);
        st = IMU_ReadReg(LSM6_CTRL3, &c3, 1u);
        if (st != HAL_OK) return st;
        if ((c3 & LSM6_CTRL3_SW_RESET) == 0u)
        {
            /* IF_CFG 不被软复位清除，这里显式写为 4 线 SPI 并关闭 I2C/I3C */
            v = LSM6_IF_CFG_SPI4W;
            st = IMU_WriteReg(LSM6_IF_CFG, &v, 1u);
            if (st != HAL_OK) return st;

            v = LSM6_CTRL3_BDU_IFINC;
            return IMU_WriteReg(LSM6_CTRL3, &v, 1u);
        }
    }
    g_imu_diag[5] = c3;
    return HAL_TIMEOUT;
}

/* 默认运行配置，供初始化及自测后恢复复用 */
static HAL_StatusTypeDef IMU_Config(void)
{
    HAL_StatusTypeDef st;
    uint8_t v, rb[8];

    st = IMU_Reset();
    if (st != HAL_OK) return st;

    /* 此时处于 power-down：关 LPF2、配置量程与滤波 */
    v = 0x00u;                                  /* LPF2_XL_EN=0，低通路径 */
    st = IMU_WriteReg(LSM6_CTRL9, &v, 1u);
    if (st != HAL_OK) return st;

    st = IMU_ReadReg(LSM6_CTRL8, &v, 1u);
    if (st != HAL_OK) return st;
    v = (uint8_t)((v & (uint8_t)~0x03u) | LSM6_CTRL8_FS4G);
    st = IMU_WriteReg(LSM6_CTRL8, &v, 1u);
    if (st != HAL_OK) return st;

    v = LSM6_CTRL6_FS2000;
    st = IMU_WriteReg(LSM6_CTRL6, &v, 1u);
    if (st != HAL_OK) return st;

    v = 0x00u;                                  /* LPF1_G_EN=0，Qvar/AH 关闭 */
    st = IMU_WriteReg(LSM6_CTRL7, &v, 1u);
    if (st != HAL_OK) return st;

    v = LSM6_INT_DRDY_XL;                       /* INT1 -> XL DRDY */
    st = IMU_WriteReg(LSM6_INT1_CTRL, &v, 1u);
    if (st != HAL_OK) return st;

    v = LSM6_INT_DRDY_G;                        /* INT2 -> GY DRDY */
    st = IMU_WriteReg(LSM6_INT2_CTRL, &v, 1u);
    if (st != HAL_OK) return st;

    v = LSM6_CTRL1_120HZ_HP;
    st = IMU_WriteReg(LSM6_CTRL1, &v, 1u);
    if (st != HAL_OK) return st;

    v = LSM6_CTRL2_120HZ_HP;
    st = IMU_WriteReg(LSM6_CTRL2, &v, 1u);
    if (st != HAL_OK) return st;

    HAL_Delay(50);                              /* 陀螺仪启动 Ton 最大 40ms */

    st = IMU_ReadReg(LSM6_CTRL1, rb, 8u);
    if (st != HAL_OK) return st;

    g_imu_diag[3] = rb[0];
    g_imu_diag[4] = rb[1];
    g_imu_diag[5] = rb[2];
    g_imu_diag[6] = rb[5];
    g_imu_diag[7] = rb[7];

    if ((rb[0] != LSM6_CTRL1_120HZ_HP) ||
        (rb[1] != LSM6_CTRL2_120HZ_HP) ||
        ((rb[2] & 0x44u) != LSM6_CTRL3_BDU_IFINC) || ((rb[2] & 0x81u) != 0u) ||
        ((rb[5] & 0x0Fu) != LSM6_CTRL6_FS2000) ||
        ((rb[7] & 0x07u) != LSM6_CTRL8_FS4G))
    {
        return HAL_ERROR;
    }
    return HAL_OK;
}

/* 仅切换 CPOL/CPHA，不重配 GPIO（调用前 CS 为高，总线空闲） */
static void IMU_SetSpiMode(uint16_t polarity, uint16_t phase)
{
    __HAL_SPI_DISABLE(&s_hspi1);
    MODIFY_REG(s_hspi1.Instance->CR1, SPI_CR1_CPOL | SPI_CR1_CPHA,
               polarity | phase);
    __HAL_SPI_ENABLE(&s_hspi1);
}

HAL_StatusTypeDef IMU_Init(void)
{
    uint8_t id = 0;
    HAL_StatusTypeDef st = HAL_ERROR;
    uint32_t i, mode;

    IMU_GPIO_Init();
    g_imu_diag[0] = 0xFFu;      /* 未读到 ID 时保留 0xFF，便于区分 SPI 未收到数据 */
    if (IMU_SPI_Init() != HAL_OK)
    {
        return HAL_ERROR;
    }

    /* 先按 Mode 3 探测 WHO_AM_I，无响应自动切 Mode 0 重试 */
    for (mode = 0u; mode < 2u; mode++)
    {
        if (mode > 0u)
        {
            IMU_SetSpiMode(SPI_POLARITY_LOW, SPI_PHASE_1EDGE);
        }
        for (i = 0u; i < 5u; i++)
        {
            st = IMU_GetWhoAmI(&id);
            g_imu_diag[0] = id;
            if ((st == HAL_OK) && (id == LSM6_ID))
            {
                break;
            }
            HAL_Delay(10);
        }
        if ((st == HAL_OK) && (id == LSM6_ID))
        {
            break;
        }
    }
    if ((st != HAL_OK) || (id != LSM6_ID))
    {
        return (st != HAL_OK) ? st : HAL_ERROR;
    }

    return IMU_Config();
}

HAL_StatusTypeDef IMU_ReadData(IMU_Data_t *out)
{
    uint8_t b[14];
    HAL_StatusTypeDef st;

    if (out == NULL) return HAL_ERROR;

    st = IMU_ReadReg(LSM6_OUT_TEMP_L, b, sizeof(b));
    if (st != HAL_OK) return st;

    out->temp_raw = (int16_t)((uint16_t)b[0]  | ((uint16_t)b[1]  << 8));
    out->gx_raw   = (int16_t)((uint16_t)b[2]  | ((uint16_t)b[3]  << 8));
    out->gy_raw   = (int16_t)((uint16_t)b[4]  | ((uint16_t)b[5]  << 8));
    out->gz_raw   = (int16_t)((uint16_t)b[6]  | ((uint16_t)b[7]  << 8));
    out->ax_raw   = (int16_t)((uint16_t)b[8]  | ((uint16_t)b[9]  << 8));
    out->ay_raw   = (int16_t)((uint16_t)b[10] | ((uint16_t)b[11] << 8));
    out->az_raw   = (int16_t)((uint16_t)b[12] | ((uint16_t)b[13] << 8));

    out->ax_g   = (float)out->ax_raw * IMU_XL_MG_PER_LSB / 1000.0f;
    out->ay_g   = (float)out->ay_raw * IMU_XL_MG_PER_LSB / 1000.0f;
    out->az_g   = (float)out->az_raw * IMU_XL_MG_PER_LSB / 1000.0f;
    out->gx_dps = (float)out->gx_raw * IMU_GY_MDPS_PER_LSB / 1000.0f;
    out->gy_dps = (float)out->gy_raw * IMU_GY_MDPS_PER_LSB / 1000.0f;
    out->gz_dps = (float)out->gz_raw * IMU_GY_MDPS_PER_LSB / 1000.0f;
    out->temp_c = 25.0f + ((float)out->temp_raw / 256.0f);
    return HAL_OK;
}

/* 等待 STATUS_REG 中 DRDY 位置位（带超时） */
static HAL_StatusTypeDef IMU_WaitDrdy(uint8_t mask)
{
    uint8_t sr = 0;
    uint32_t i;

    for (i = 0; i < 100u; i++)
    {
        if (IMU_ReadReg(LSM6_STATUS_REG, &sr, 1u) != HAL_OK) return HAL_ERROR;
        if ((sr & mask) != 0u) return HAL_OK;
        HAL_Delay(1);
    }
    return HAL_TIMEOUT;
}

static HAL_StatusTypeDef IMU_ReadAxisRaw(uint8_t start_reg, int16_t v[3])
{
    uint8_t b[6];
    int i;

    if (IMU_ReadReg(start_reg, b, sizeof(b)) != HAL_OK) return HAL_ERROR;
    for (i = 0; i < 3; i++)
    {
        v[i] = (int16_t)((uint16_t)b[2 * i] | ((uint16_t)b[2 * i + 1] << 8));
    }
    return HAL_OK;
}

/* 等 DRDY 丢 1 帧后取 IMU_ST_SAMPLES 帧平均（乘灵敏度换算） */
static HAL_StatusTypeDef IMU_ReadAvg(uint8_t start_reg, uint8_t mask, float scale, float avg[3])
{
    HAL_StatusTypeDef st;
    int16_t raw[3];
    int i, j;

    st = IMU_WaitDrdy(mask);
    if (st != HAL_OK) return st;
    st = IMU_ReadAxisRaw(start_reg, raw);       /* 丢弃残留帧 */
    if (st != HAL_OK) return st;

    for (j = 0; j < 3; j++) avg[j] = 0.0f;
    for (i = 0; i < (int)IMU_ST_SAMPLES; i++)
    {
        st = IMU_WaitDrdy(mask);
        if (st != HAL_OK) return st;
        st = IMU_ReadAxisRaw(start_reg, raw);
        if (st != HAL_OK) return st;
        for (j = 0; j < 3; j++) avg[j] += (float)raw[j] * scale;
    }
    for (j = 0; j < 3; j++) avg[j] /= (float)IMU_ST_SAMPLES;
    return HAL_OK;
}

HAL_StatusTypeDef IMU_SelfTest(IMU_SelfTest_t *res)
{
    HAL_StatusTypeDef st;
    float off[3], on[3], d;
    uint8_t v;
    int j;

    if (res == NULL) return HAL_ERROR;
    memset(res, 0, sizeof(*res));

    st = IMU_Reset();
    if (st != HAL_OK) goto fail;

    /* ---- 1) 加速度计自测：60Hz, ±4g, ST_XL=10(负向)，判据 50~1700 mg ---- */
    v = 0x05u;                                  /* ODR 60Hz, HP */
    st = IMU_WriteReg(LSM6_CTRL1, &v, 1u);
    if (st != HAL_OK) goto fail;
    st = IMU_ReadReg(LSM6_CTRL8, &v, 1u);
    if (st != HAL_OK) goto fail;
    v = (uint8_t)((v & (uint8_t)~0x03u) | LSM6_CTRL8_FS4G);
    st = IMU_WriteReg(LSM6_CTRL8, &v, 1u);
    if (st != HAL_OK) goto fail;
    HAL_Delay(100);

    st = IMU_ReadAvg(LSM6_OUTX_L_A, 0x01u, IMU_XL_MG_PER_LSB, off);
    if (st != HAL_OK) goto fail;

    st = IMU_ReadReg(LSM6_CTRL10, &v, 1u);
    if (st != HAL_OK) goto fail;
    v = (uint8_t)((v & (uint8_t)~LSM6_CTRL10_ST_XL_MSK) | 0x02u);
    st = IMU_WriteReg(LSM6_CTRL10, &v, 1u);
    if (st != HAL_OK) goto fail;
    HAL_Delay(100);

    st = IMU_ReadAvg(LSM6_OUTX_L_A, 0x01u, IMU_XL_MG_PER_LSB, on);
    if (st != HAL_OK) goto fail;

    res->xl_pass = 1u;
    for (j = 0; j < 3; j++)
    {
        d = fabsf(on[j] - off[j]);
        res->xl_dmg[j] = d;
        if ((d < 50.0f) || (d > 1700.0f)) res->xl_pass = 0u;
    }

    /* 关闭加速度自测与加速度计 */
    st = IMU_ReadReg(LSM6_CTRL10, &v, 1u);
    if (st != HAL_OK) goto fail;
    v = (uint8_t)(v & (uint8_t)~LSM6_CTRL10_ST_XL_MSK);
    st = IMU_WriteReg(LSM6_CTRL10, &v, 1u);
    if (st != HAL_OK) goto fail;
    v = 0x00u;
    st = IMU_WriteReg(LSM6_CTRL1, &v, 1u);
    if (st != HAL_OK) goto fail;

    /* ---- 2) 陀螺仪自测：240Hz, ±2000dps, ST_G=01(正向)，判据 150~700 dps ---- */
    v = 0x07u;                                  /* ODR 240Hz, HP */
    st = IMU_WriteReg(LSM6_CTRL2, &v, 1u);
    if (st != HAL_OK) goto fail;
    v = LSM6_CTRL6_FS2000;
    st = IMU_WriteReg(LSM6_CTRL6, &v, 1u);
    if (st != HAL_OK) goto fail;
    HAL_Delay(100);

    st = IMU_ReadAvg(LSM6_OUTX_L_G, 0x02u, IMU_GY_MDPS_PER_LSB, off);
    if (st != HAL_OK) goto fail;

    st = IMU_ReadReg(LSM6_CTRL10, &v, 1u);
    if (st != HAL_OK) goto fail;
    v = (uint8_t)((v & (uint8_t)~LSM6_CTRL10_ST_G_MSK) | 0x04u);
    st = IMU_WriteReg(LSM6_CTRL10, &v, 1u);
    if (st != HAL_OK) goto fail;
    HAL_Delay(100);

    st = IMU_ReadAvg(LSM6_OUTX_L_G, 0x02u, IMU_GY_MDPS_PER_LSB, on);
    if (st != HAL_OK) goto fail;

    res->gy_pass = 1u;
    for (j = 0; j < 3; j++)
    {
        d = fabsf(on[j] - off[j]);              /* mdps */
        res->gy_ddps[j] = d / 1000.0f;
        if ((d < 150000.0f) || (d > 700000.0f)) res->gy_pass = 0u;
    }

    /* 恢复默认配置（含软复位，自动清除自测位） */
    st = IMU_Config();
    if (st != HAL_OK) return st;
    return HAL_OK;

fail:
    g_imu_diag[1] = (uint32_t)st;
    (void)IMU_Config();
    return st;
}

uint8_t IMU_Test(void)
{
    IMU_Data_t d;
    HAL_StatusTypeDef st;
    uint8_t status = 0;
    float ax = 0, ay = 0, az = 0, gx = 0, gy = 0, gz = 0, temp = 0, norm;
    uint32_t i, waited;

    printf("\r\n[IMU_TEST] start...\r\n");
    st = IMU_Init();
    if (st != HAL_OK)
    {
        printf("[IMU_TEST] FAIL: init 0x%02X (WHO=0x%02X, expect 0x%02X, hal=%lu, err=0x%04lX, mode=%u, clk=%lu)\r\n",
               (unsigned)st, (unsigned)g_imu_diag[0], (unsigned)LSM6_ID,
               (unsigned long)g_imu_diag[1], (unsigned long)g_imu_diag[2],
               (unsigned)((SPI1->CR1 & SPI_CR1_CPOL) != 0u ? 3u : 0u),
               (unsigned long)SystemCoreClock);
        return 0;
    }

    for (i = 0; i < 20u; i++)
    {
        waited = 0;
        while (waited < 100u)
        {
            if (IMU_ReadReg(LSM6_STATUS_REG, &status, 1u) != HAL_OK)
            {
                printf("[IMU_TEST] FAIL: read status\r\n");
                return 0;
            }
            if ((status & LSM6_STATUS_XLDA_GDA) == LSM6_STATUS_XLDA_GDA) break;
            HAL_Delay(1);
            waited++;
        }
        if (waited >= 100u)
        {
            printf("[IMU_TEST] FAIL: DRDY timeout\r\n");
            return 0;
        }
        if (i == 0u)
        {
            printf("[IMU_TEST] WHO=0x%02X INT1=%d INT2=%d\r\n",
                   (unsigned)g_imu_diag[0],
                   (int)HAL_GPIO_ReadPin(IMU_INT1_GPIO_PORT, IMU_INT1_PIN),
                   (int)HAL_GPIO_ReadPin(IMU_INT2_GPIO_PORT, IMU_INT2_PIN));
        }

        st = IMU_ReadData(&d);
        if (st != HAL_OK)
        {
            printf("[IMU_TEST] FAIL: read data\r\n");
            return 0;
        }
        ax += d.ax_g; ay += d.ay_g; az += d.az_g;
        gx += d.gx_dps; gy += d.gy_dps; gz += d.gz_dps;
        temp += d.temp_c;

        if ((i < 3u) || (i == 19u))
        {
            printf("  #%02lu A=[%+.3f %+.3f %+.3f]g G=[%+.2f %+.2f %+.2f]dps T=%.2fC\r\n",
                   (unsigned long)i, d.ax_g, d.ay_g, d.az_g,
                   d.gx_dps, d.gy_dps, d.gz_dps, d.temp_c);
        }
    }

    ax /= 20.0f; ay /= 20.0f; az /= 20.0f;
    gx /= 20.0f; gy /= 20.0f; gz /= 20.0f;
    temp /= 20.0f;
    norm = sqrtf(ax * ax + ay * ay + az * az);
    printf("[IMU_TEST] AVG A=[%+.3f %+.3f %+.3f]g (|A|=%.3fg) G=[%+.2f %+.2f %+.2f]dps T=%.2fC\r\n",
           ax, ay, az, norm, gx, gy, gz, temp);

    if ((norm < 0.85f) || (norm > 1.15f))
    {
        printf("[IMU_TEST] FAIL: |A| out of [0.85, 1.15]g (keep board still?)\r\n");
        return 0;
    }
    if ((fabsf(gx) > 20.0f) || (fabsf(gy) > 20.0f) || (fabsf(gz) > 20.0f))
    {
        printf("[IMU_TEST] FAIL: gyro bias > 20dps (keep board still?)\r\n");
        return 0;
    }
    if ((temp < -40.0f) || (temp > 85.0f))
    {
        printf("[IMU_TEST] FAIL: temperature out of [-40, 85]C\r\n");
        return 0;
    }

    printf("[IMU_TEST] PASS\r\n");
    return 1;
}
