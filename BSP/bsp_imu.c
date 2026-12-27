/*
 * LSM6DSV32X (U501) BSP 驱动 —— 4 线 SPI1（STM32L431VCTx，HAL 自包含 GPIO 配置，不依赖 CubeMX spi.c）
 *
 * 原理图连接：
 *   SCK=PA1(AF5), MOSI(SDI)=PA7(AF5), MISO(SDO)=PA6(AF5), CS=PA4(软件控制，外部 R501 10k 上拉到 3V3_UNI)
 *   VDD/VDD_IO = +3V3_UNI（PB2 拉低导通）
 *
 * SPI 参数：Mode 3（CPOL=1, CPHA=1），MSB first，软件 NSS，PCLK2=80MHz / 16 = 5MHz（芯片上限 10MHz）
 * 读帧：CS↓ -> [reg|0x80] + N 个 dummy 字节连发连收 -> CS↑（全程 CS 保持低，IF_INC=1 地址自增）
 * 写帧：CS↓ -> [reg&0x7F] + N 个数据字节发送 -> CS↑
 */
#include "includes.h"

/* 寄存器地址 */
#define LSM6_WHO_AM_I        0x0Fu
#define LSM6_CTRL1           0x10u
#define LSM6_CTRL2           0x11u
#define LSM6_CTRL3           0x12u
#define LSM6_CTRL6           0x15u
#define LSM6_CTRL8           0x17u
#define LSM6_CTRL10          0x19u
#define LSM6_STATUS_REG      0x1Eu
#define LSM6_OUT_TEMP_L      0x20u
#define LSM6_OUTX_L_G        0x22u
#define LSM6_OUTX_L_A        0x28u

#define LSM6_ID              0x70u

/* CTRL3 位：BDU=0x40, IF_INC=0x04, SW_RESET=0x01 */
#define LSM6_CTRL3_BDU_IFINC 0x44u

#define IMU_XFER_MAX         64u
#define IMU_SPI_TIMEOUT_MS   100u

static SPI_HandleTypeDef s_hspi1;
static uint8_t  s_fs_xl_code = IMU_DEFAULT_FS_XL_CODE;  /* 当前 FS_XL 编码，用于灵敏度换算 */
static uint8_t  s_fs_g_code  = IMU_DEFAULT_FS_G_CODE;   /* 当前 FS_G 编码 */

volatile uint32_t g_imu_diag[8];

static void IMU_GPIO_And_PowerInit(void);
static HAL_StatusTypeDef IMU_SPI_Init(void);
static HAL_StatusTypeDef IMU_ConfigSensor(void);
static void IMU_CS_Low(void);
static void IMU_CS_High(void);
static HAL_StatusTypeDef IMU_WaitDrdy(uint8_t mask);
static float IMU_XlMgPerLsb(void);
static float IMU_GyMdpsPerLsb(void);

/* CS 前后留一点建立/保持时间（mode3 要求 t_su(CS)>=5ns, t_h(CS)>=20ns） */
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

static void IMU_GPIO_And_PowerInit(void)
{
    GPIO_InitTypeDef g = {0};

    /* 确保 +3V3_UNI 已打开（PB2 低电平导通），再等电源轨稳定 + 芯片 boot(最大10ms) */
    __HAL_RCC_GPIOB_CLK_ENABLE();
    g.Pin = IMU_PWR_PIN;
    g.Mode = GPIO_MODE_OUTPUT_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(IMU_PWR_GPIO_PORT, &g);
    HAL_GPIO_WritePin(IMU_PWR_GPIO_PORT, IMU_PWR_PIN, GPIO_PIN_RESET);
    HAL_Delay(50);

    /* L431 的 SPI1 内核时钟固定为 PCLK2 (80MHz)，无独立时钟源选择寄存器 */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_SPI1_CLK_ENABLE();

    /* 先把 CS(PA4) 输出高，再切换其它引脚到 AF，保证芯片在初始化期间不被误选中 */
    HAL_GPIO_WritePin(IMU_CS_GPIO_PORT, IMU_CS_PIN, GPIO_PIN_SET);
    g.Pin = IMU_CS_PIN;
    g.Mode = GPIO_MODE_OUTPUT_PP;
    g.Pull = GPIO_NOPULL;          /* 外部已有 R501 10k 上拉 */
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(IMU_CS_GPIO_PORT, &g);

    /* PA1(SCK) / PA7(MOSI)：复用推挽 */
    g.Pin = IMU_SCK_PIN | IMU_MOSI_PIN;
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = IMU_SPI_AF;
    HAL_GPIO_Init(GPIOA, &g);

    /* PA6(MISO)：复用输入，外部无强上拉需求，使用 NOPULL（由 IMU SDO 驱动） */
    g.Pin = IMU_MISO_PIN;
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = IMU_SPI_AF;
    HAL_GPIO_Init(GPIOA, &g);
}

static HAL_StatusTypeDef IMU_SPI_Init(void)
{
    /* 先禁用，确保完全重新配置（重试/重复调用安全） */
    __HAL_SPI_DISABLE(&s_hspi1);
    s_hspi1.Instance = SPI1;
    s_hspi1.Init.Mode              = SPI_MODE_MASTER;
    s_hspi1.Init.Direction         = SPI_DIRECTION_2LINES;
    s_hspi1.Init.DataSize          = SPI_DATASIZE_8BIT;
    s_hspi1.Init.CLKPolarity       = SPI_POLARITY_HIGH;    /* Mode 3: SCK 空闲为高 */
    s_hspi1.Init.CLKPhase          = SPI_PHASE_2EDGE;      /* 下降沿驱动，上升沿采样 */
    s_hspi1.Init.NSS               = SPI_NSS_SOFT;         /* CS 用软件 GPIO 控制，整帧保持低 */
    s_hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16; /* 80MHz/16 = 5MHz <= 10MHz */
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
    uint8_t tx[IMU_XFER_MAX + 1u];
    HAL_StatusTypeDef st;

    if ((buf == NULL) || (len == 0u) || (len > IMU_XFER_MAX))
    {
        return HAL_ERROR;
    }

    tx[0] = (uint8_t)(reg & 0x7Fu);   /* bit7=RW=0 写 */
    memcpy(&tx[1], buf, len);

    IMU_CS_Low();
    st = HAL_SPI_Transmit(&s_hspi1, tx, (uint16_t)(len + 1u), IMU_SPI_TIMEOUT_MS);
    IMU_CS_High();

    g_imu_diag[1] = (uint32_t)st;
    g_imu_diag[2] = HAL_SPI_GetError(&s_hspi1);
    return st;
}

HAL_StatusTypeDef IMU_ReadReg(uint8_t reg, uint8_t *buf, uint16_t len)
{
    uint8_t tx[IMU_XFER_MAX + 1u];
    uint8_t rx[IMU_XFER_MAX + 1u];
    HAL_StatusTypeDef st;

    if ((buf == NULL) || (len == 0u) || (len > IMU_XFER_MAX))
    {
        return HAL_ERROR;
    }

    tx[0] = (uint8_t)(reg | 0x80u);   /* bit7=RW=1 读 */
    memset(&tx[1], 0x00, len);

    IMU_CS_Low();
    st = HAL_SPI_TransmitReceive(&s_hspi1, tx, rx, (uint16_t)(len + 1u), IMU_SPI_TIMEOUT_MS);
    IMU_CS_High();

    g_imu_diag[1] = (uint32_t)st;
    g_imu_diag[2] = HAL_SPI_GetError(&s_hspi1);
    if (st == HAL_OK)
    {
        memcpy(buf, &rx[1], len);     /* 第 1 字节是发地址阶段的回读，丢弃 */
    }
    return st;
}

HAL_StatusTypeDef IMU_GetWhoAmI(uint8_t *id)
{
    return IMU_ReadReg(LSM6_WHO_AM_I, id, 1u);
}

/* 配置芯片运行参数（不含 GPIO/SPI 初始化），供 IMU_Init 和自测后恢复复用 */
static HAL_StatusTypeDef IMU_ConfigSensor(void)
{
    HAL_StatusTypeDef st;
    uint8_t v = 0, c3 = 0, c6 = 0, c8 = 0;
    uint8_t rb[8];   /* 0x10..0x17: CTRL1, CTRL2, CTRL3, CTRL4, CTRL5, CTRL6, CTRL7, CTRL8 */

    /* 软件复位：CTRL3.SW_RESET=1，轮询直到自清零 */
    st = IMU_WriteReg(LSM6_CTRL3, &(uint8_t){0x01u}, 1u);
    if (st != HAL_OK) return st;

    uint8_t sw_done = 0;
    for (int i = 0; i < 30; i++)
    {
        HAL_Delay(1);
        if (IMU_ReadReg(LSM6_CTRL3, &c3, 1u) == HAL_OK && (c3 & 0x01u) == 0u)
        {
            sw_done = 1;
            break;
        }
    }
    if (!sw_done)
    {
        g_imu_diag[5] = c3;
        return HAL_TIMEOUT;
    }

    /* BDU=1（防止高低字节读到不同批次），IF_INC=1（多字节地址自增） */
    if (IMU_WriteReg(LSM6_CTRL3, &(uint8_t){LSM6_CTRL3_BDU_IFINC}, 1u) != HAL_OK) return HAL_ERROR;

    /* 加速度 ±4g：CTRL8.FS_XL = 0，读改写保留 bit2 等保留位 */
    if (IMU_ReadReg(LSM6_CTRL8, &c8, 1u) != HAL_OK) return HAL_ERROR;
    c8 = (uint8_t)((c8 & ~0x03u) | (IMU_DEFAULT_FS_XL_CODE & 0x03u));
    if (IMU_WriteReg(LSM6_CTRL8, &c8, 1u) != HAL_OK) return HAL_ERROR;
    s_fs_xl_code = (uint8_t)(IMU_DEFAULT_FS_XL_CODE & 0x03u);

    /* 陀螺仪 ±2000dps：CTRL6.FS_G = 0x4，读改写保留 LPF1_G_BW */
    if (IMU_ReadReg(LSM6_CTRL6, &c6, 1u) != HAL_OK) return HAL_ERROR;
    c6 = (uint8_t)((c6 & ~0x0Fu) | (IMU_DEFAULT_FS_G_CODE & 0x0Fu));
    if (IMU_WriteReg(LSM6_CTRL6, &c6, 1u) != HAL_OK) return HAL_ERROR;
    s_fs_g_code = (uint8_t)(IMU_DEFAULT_FS_G_CODE & 0x0Fu);

    /* 开启 XL / GY：ODR = 120Hz (0x6)，OP_MODE = 000（高性能模式） */
    v = 0x06u;
    if (IMU_WriteReg(LSM6_CTRL1, &v, 1u) != HAL_OK) return HAL_ERROR;
    if (IMU_WriteReg(LSM6_CTRL2, &v, 1u) != HAL_OK) return HAL_ERROR;

    HAL_Delay(50);   /* 陀螺仪启动时间 Ton 最大 40ms，滤波链建立余量 */

    /* 回读验证配置确实写入生效 */
    if (IMU_ReadReg(LSM6_CTRL1, rb, 8u) != HAL_OK) return HAL_ERROR;
    g_imu_diag[3] = rb[0];
    g_imu_diag[4] = rb[1];
    g_imu_diag[5] = rb[2];
    g_imu_diag[6] = rb[5];
    g_imu_diag[7] = rb[7];

    if ((rb[0] != 0x06u) ||
        (rb[1] != 0x06u) ||
        ((rb[2] & 0x44u) != 0x44u) || ((rb[2] & 0x81u) != 0u) ||
        ((rb[5] & 0x0Fu) != (IMU_DEFAULT_FS_G_CODE & 0x0Fu)) ||
        ((rb[7] & 0x03u) != (IMU_DEFAULT_FS_XL_CODE & 0x03u)))
    {
        return HAL_ERROR;
    }

    return HAL_OK;
}

HAL_StatusTypeDef IMU_Init(void)
{
    uint8_t id = 0;
    HAL_StatusTypeDef st = HAL_ERROR;

    IMU_GPIO_And_PowerInit();
    if (IMU_SPI_Init() != HAL_OK)
    {
        return HAL_ERROR;
    }

    /* 上电/复位后重试读 WHO_AM_I，期望 0x70 */
    for (int i = 0; i < 5; i++)
    {
        st = IMU_GetWhoAmI(&id);
        g_imu_diag[0] = id;
        if ((st == HAL_OK) && (id == LSM6_ID))
        {
            break;
        }
        HAL_Delay(10);
    }

    if ((st != HAL_OK) || (id != LSM6_ID))
    {
        return (st != HAL_OK) ? st : HAL_ERROR;
    }

    return IMU_ConfigSensor();
}

static float IMU_XlMgPerLsb(void)
{
    switch (s_fs_xl_code)
    {
        case 0x00u: return 0.122f;   /* ±4g */
        case 0x01u: return 0.244f;   /* ±8g */
        case 0x02u: return 0.488f;   /* ±16g */
        default:    return 0.976f;   /* ±32g */
    }
}

static float IMU_GyMdpsPerLsb(void)
{
    switch (s_fs_g_code)
    {
        case 0x00u: return 4.375f;   /* ±125dps */
        case 0x01u: return 8.750f;   /* ±250dps */
        case 0x02u: return 17.50f;   /* ±500dps */
        case 0x03u: return 35.0f;    /* ±1000dps */
        case 0x0Cu: return 140.0f;   /* ±4000dps */
        default:    return 70.0f;    /* 0x4: ±2000dps */
    }
}

HAL_StatusTypeDef IMU_ReadData(IMU_Data_t *out)
{
    uint8_t b[14];   /* 0x20..0x2D: TEMP(2) + GYRO(6) + ACCEL(6) */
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

    float mg_lsb = IMU_XlMgPerLsb();
    float mdps_lsb = IMU_GyMdpsPerLsb();

    out->ax_g = (float)out->ax_raw * mg_lsb / 1000.0f;
    out->ay_g = (float)out->ay_raw * mg_lsb / 1000.0f;
    out->az_g = (float)out->az_raw * mg_lsb / 1000.0f;

    out->gx_dps = (float)out->gx_raw * mdps_lsb / 1000.0f;
    out->gy_dps = (float)out->gy_raw * mdps_lsb / 1000.0f;
    out->gz_dps = (float)out->gz_raw * mdps_lsb / 1000.0f;

    /* 数据手册：25°C 时典型输出 0 LSB，温度灵敏度 256 LSB/°C */
    out->temp_c = 25.0f + ((float)out->temp_raw / 256.0f);
    return HAL_OK;
}

/* 等待 STATUS_REG(0x1E) 中指定 DRDY 位置位（带超时，避免异常时死循环） */
static HAL_StatusTypeDef IMU_WaitDrdy(uint8_t mask)
{
    uint8_t sr = 0;
    for (int i = 0; i < 100; i++)   /* 最长约 100ms */
    {
        if (IMU_ReadReg(LSM6_STATUS_REG, &sr, 1u) != HAL_OK) return HAL_ERROR;
        if ((sr & mask) != 0u) return HAL_OK;
        HAL_Delay(1);
    }
    return HAL_TIMEOUT;
}

/* 从 OUTX_L_A(0x28) 或 OUTX_L_G(0x22) 读取三轴原始值 */
static HAL_StatusTypeDef IMU_ReadAxisRaw3(uint8_t start_reg, int16_t v[3])
{
    uint8_t b[6];
    if (IMU_ReadReg(start_reg, b, 6u) != HAL_OK) return HAL_ERROR;
    for (int i = 0; i < 3; i++)
    {
        v[i] = (int16_t)((uint16_t)b[2 * i] | ((uint16_t)b[2 * i + 1] << 8));
    }
    return HAL_OK;
}

HAL_StatusTypeDef IMU_SelfTest(IMU_SelfTest_t *res)
{
    HAL_StatusTypeDef st;
    int16_t raw[3];
    float off[3], on[3], d[3];
    uint8_t c10 = 0;
    uint8_t all_ok = 1;

    if (res == NULL) return HAL_ERROR;
    memset(res, 0, sizeof(*res));

    /* ---- 软件复位并开 BDU/IF_INC，初始 XL/GY 都处于 Power-Down ---- */
    st = IMU_WriteReg(LSM6_CTRL3, &(uint8_t){0x01u}, 1u);
    if (st != HAL_OK) return st;
    for (int i = 0; i < 30; i++)
    {
        HAL_Delay(1);
        if (IMU_ReadReg(LSM6_CTRL3, &c10, 1u) == HAL_OK && (c10 & 0x01u) == 0u) break;
    }
    if (IMU_WriteReg(LSM6_CTRL3, &(uint8_t){LSM6_CTRL3_BDU_IFINC}, 1u) != HAL_OK) return HAL_ERROR;

    /* ================= 1) 加速度计自测：60Hz, ±4g, ST_NEGATIVE ================= */
    /* CTRL1 = ODR_XL 0x5 (60Hz), OP_MODE_XL=000 HP */
    if (IMU_WriteReg(LSM6_CTRL1, &(uint8_t){0x05u}, 1u) != HAL_OK) goto fail;
    if (IMU_ReadReg(LSM6_CTRL8, &c10, 1u) != HAL_OK) goto fail;
    c10 = (uint8_t)(c10 & ~0x03u);   /* FS_XL=00 -> ±4g */
    if (IMU_WriteReg(LSM6_CTRL8, &c10, 1u) != HAL_OK) goto fail;
    s_fs_xl_code = 0x00u;
    HAL_Delay(100);

    if (IMU_WaitDrdy(0x01u) != HAL_OK) goto fail;              /* STATUS_REG.XLDA = bit0 */
    if (IMU_ReadAxisRaw3(LSM6_OUTX_L_A, raw) != HAL_OK) goto fail; /* 丢弃 dummy 帧 */

    memset(off, 0, sizeof(off));
    for (int n = 0; n < 5; n++)
    {
        if (IMU_WaitDrdy(0x01u) != HAL_OK) goto fail;
        if (IMU_ReadAxisRaw3(LSM6_OUTX_L_A, raw) != HAL_OK) goto fail;
        for (int j = 0; j < 3; j++) off[j] += (float)raw[j] * 0.122f;   /* mg */
    }
    for (int j = 0; j < 3; j++) off[j] /= 5.0f;

    /* CTRL10.ST_XL = 2 (negative self-test)，ST_G 保持 0 */
    if (IMU_ReadReg(LSM6_CTRL10, &c10, 1u) != HAL_OK) goto fail;
    c10 = (uint8_t)((c10 & ~0x03u) | 0x02u);
    if (IMU_WriteReg(LSM6_CTRL10, &c10, 1u) != HAL_OK) goto fail;
    HAL_Delay(100);

    if (IMU_WaitDrdy(0x01u) != HAL_OK) goto fail;
    if (IMU_ReadAxisRaw3(LSM6_OUTX_L_A, raw) != HAL_OK) goto fail;

    memset(on, 0, sizeof(on));
    for (int n = 0; n < 5; n++)
    {
        if (IMU_WaitDrdy(0x01u) != HAL_OK) goto fail;
        if (IMU_ReadAxisRaw3(LSM6_OUTX_L_A, raw) != HAL_OK) goto fail;
        for (int j = 0; j < 3; j++) on[j] += (float)raw[j] * 0.122f;
    }
    for (int j = 0; j < 3; j++) on[j] /= 5.0f;

    res->xl_pass = 1u;
    for (int j = 0; j < 3; j++)
    {
        d[j] = fabsf(on[j] - off[j]);
        res->xl_dmg[j] = d[j];
        if ((d[j] < 50.0f) || (d[j] > 1700.0f)) res->xl_pass = 0u;
    }

    /* 关闭加速度自测并关闭加速度计，准备陀螺仪自测 */
    if (IMU_ReadReg(LSM6_CTRL10, &c10, 1u) != HAL_OK) goto fail;
    c10 = (uint8_t)(c10 & ~0x03u);
    if (IMU_WriteReg(LSM6_CTRL10, &c10, 1u) != HAL_OK) goto fail;
    if (IMU_WriteReg(LSM6_CTRL1, &(uint8_t){0x00u}, 1u) != HAL_OK) goto fail;

    /* ================= 2) 陀螺仪自测：240Hz, ±2000dps, ST_POSITIVE ================= */
    if (IMU_WriteReg(LSM6_CTRL2, &(uint8_t){0x07u}, 1u) != HAL_OK) goto fail; /* ODR_G = 240Hz (0x7), HP */
    if (IMU_ReadReg(LSM6_CTRL6, &c10, 1u) != HAL_OK) goto fail;
    c10 = (uint8_t)((c10 & ~0x0Fu) | 0x04u);   /* FS_G = 0x4 -> ±2000dps */
    if (IMU_WriteReg(LSM6_CTRL6, &c10, 1u) != HAL_OK) goto fail;
    s_fs_g_code = 0x04u;
    HAL_Delay(100);

    if (IMU_WaitDrdy(0x02u) != HAL_OK) goto fail;              /* STATUS_REG.GDA = bit1 */
    if (IMU_ReadAxisRaw3(LSM6_OUTX_L_G, raw) != HAL_OK) goto fail;

    memset(off, 0, sizeof(off));
    for (int n = 0; n < 5; n++)
    {
        if (IMU_WaitDrdy(0x02u) != HAL_OK) goto fail;
        if (IMU_ReadAxisRaw3(LSM6_OUTX_L_G, raw) != HAL_OK) goto fail;
        for (int j = 0; j < 3; j++) off[j] += (float)raw[j] * 70.0f;   /* mdps */
    }
    for (int j = 0; j < 3; j++) off[j] /= 5.0f;

    /* CTRL10.ST_G = 1 (positive self-test)，位于 bits[3:2] */
    if (IMU_ReadReg(LSM6_CTRL10, &c10, 1u) != HAL_OK) goto fail;
    c10 = (uint8_t)((c10 & ~0x0Cu) | (0x01u << 2));
    if (IMU_WriteReg(LSM6_CTRL10, &c10, 1u) != HAL_OK) goto fail;
    HAL_Delay(100);

    if (IMU_WaitDrdy(0x02u) != HAL_OK) goto fail;
    if (IMU_ReadAxisRaw3(LSM6_OUTX_L_G, raw) != HAL_OK) goto fail;

    memset(on, 0, sizeof(on));
    for (int n = 0; n < 5; n++)
    {
        if (IMU_WaitDrdy(0x02u) != HAL_OK) goto fail;
        if (IMU_ReadAxisRaw3(LSM6_OUTX_L_G, raw) != HAL_OK) goto fail;
        for (int j = 0; j < 3; j++) on[j] += (float)raw[j] * 70.0f;
    }
    for (int j = 0; j < 3; j++) on[j] /= 5.0f;

    res->gy_pass = 1u;
    for (int j = 0; j < 3; j++)
    {
        d[j] = fabsf(on[j] - off[j]) / 1000.0f;   /* mdps -> dps */
        res->gy_ddps[j] = d[j];
        if ((d[j] < 150.0f) || (d[j] > 700.0f)) res->gy_pass = 0u;
    }

    goto restore;

fail:
    all_ok = 0u;

restore:
    /* 关闭自测位并恢复默认 120Hz 配置（若总线异常也再尝试一次完整 IMU_Init） */
    if (all_ok)
    {
        if (IMU_ReadReg(LSM6_CTRL10, &c10, 1u) == HAL_OK)
        {
            c10 = (uint8_t)(c10 & ~0x0Fu);
            IMU_WriteReg(LSM6_CTRL10, &c10, 1u);
        }
        if (IMU_ConfigSensor() != HAL_OK) all_ok = 0u;
    }
    if (!all_ok)
    {
        (void)IMU_Init();
        return HAL_ERROR;
    }
    return HAL_OK;
}
