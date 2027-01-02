/**
 * @file    bsp_imu.c
 * @author  残橘子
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
    g.Pin   =       IMU_CS_PIN;
    g.Mode  =       GPIO_MODE_OUTPUT_PP;
    g.Pull  =       GPIO_NOPULL;
    g.Speed =       GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(IMU_CS_GPIO_PORT, &g);

    /* PA1/PA6/PA7 -> SPI1 AF5 */
    /* 给 PA6 开启内部下拉，PA1/PA7 保持无上下拉 */
    g.Pin       = IMU_SCK_PIN | IMU_MOSI_PIN;
    g.Mode      = GPIO_MODE_AF_PP;
    g.Pull      = GPIO_NOPULL;
    g.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = IMU_SPI_AF;
    HAL_GPIO_Init(GPIOA, &g);

    g.Pin       = IMU_MISO_PIN;
    g.Pull      = GPIO_PULLDOWN;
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
    s_hspi1.Init.CLKPolarity       = SPI_POLARITY_HIGH;   /* Mode 3 (CPOL == 1) */
    s_hspi1.Init.CLKPhase          = SPI_PHASE_2EDGE;     /* Mode 3 (CPHA == 1) */    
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

//IMU 写寄存器操作  
HAL_StatusTypeDef IMU_WriteReg(uint8_t reg, const uint8_t *buf, uint16_t len)
{
    uint8_t tx_buf[IMU_XFER_MAX + 1u];
    HAL_StatusTypeDef st;

    if ((buf == NULL) || (len == 0u) || (len > IMU_XFER_MAX))
    {
        return HAL_ERROR;
    }

    tx_buf[0] = reg & 0x7Fu;  // 仅使 bit7 = 0: write
    memcpy(&tx_buf[1], buf, len);   //从 buf 复制 len 个字节到 tx_buf[1] 开始的位置

    IMU_CS_Low();   //拉低CS引脚 --> 选中从机
    st = HAL_SPI_Transmit(&s_hspi1, tx_buf, len + 1u, IMU_SPI_TIMEOUT_MS);
    IMU_CS_High();

    //保留诊断状态字节
    g_imu_diag[1] = (uint32_t)st;
    g_imu_diag[2] = HAL_SPI_GetError(&s_hspi1);
    return st;
}

/* 一帧内完成「发读地址 + 收数据」，避免 CS 保持低期间两次 HAL 调用间的时钟间隙 */
HAL_StatusTypeDef IMU_ReadReg(uint8_t reg, uint8_t *buf, uint16_t len)
{

    //预留命令字节
    uint8_t tx[IMU_XFER_MAX + 1u];
    uint8_t rx[IMU_XFER_MAX + 1u];
    HAL_StatusTypeDef st;

    if ((buf == NULL) || (len == 0u) || (len > IMU_XFER_MAX))
    {
        return HAL_ERROR;
    }
    tx[0] = (uint8_t)(reg | 0x80u); //reg | 0x80 ：bit7 置 1，表示 SPI 读；
    memset(&tx[1], 0x55u, len);     //从 `tx[1]` 开始，连续 `len` 个字节，全部填成 `0xFF`。

    IMU_CS_Low();
    //使用SPI1 将tx发送缓冲区中的数据 传进 rx -->  实际长度是 (len+1) --> 超时时间100ms
    st = HAL_SPI_TransmitReceive(&s_hspi1, tx, rx,
                                 (uint16_t)(len + 1u), IMU_SPI_TIMEOUT_MS);
    IMU_CS_High();

    if (st == HAL_OK)
    {
        memcpy(buf, &rx[1], len);   /* rx[0] 是地址周期时的哑字节 */
    }
    g_imu_diag[1] = (uint32_t)st;
    g_imu_diag[2] = HAL_SPI_GetError(&s_hspi1);     //返回SPI错误码
    return st;
}

HAL_StatusTypeDef IMU_GetWhoAmI(uint8_t *id)
{
    //发送WHO_AM_I指令 -->  回复设备号存入id寄存器
    return IMU_ReadReg(LSM6_WHO_AM_I, id, 1u);
}

/* 
 * 触发并轮询等待 LSM6 软复位完成，一旦复位结束就重新配置 SPI 接口（IF_CFG，因其不受软复位影响），
 * 再设置 BDU 和地址自增（CTRL3），为后续正常读写传感器数据做好准备
 */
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
        //将LSM6_CTRL3 寄存器中一字节内容 --> c3地址
        st = IMU_ReadReg(LSM6_CTRL3, &c3, 1u);
        
        if (st != HAL_OK) return st;                
        
        if ((c3 & LSM6_CTRL3_SW_RESET) == 0u)       //复位已经完成 --> 继续初始化
        {
            /* IF_CFG 不被软复位清除，这里显式写为 4 线 SPI 并关闭 I2C/I3C */
            v = LSM6_IF_CFG_SPI4W;                              //4 线 SPI 模式，同时关闭 I2C/I3C 接口。
            st = IMU_WriteReg(LSM6_IF_CFG, &v, 1u);
            if (st != HAL_OK) return st;

            v = LSM6_CTRL3_BDU_IFINC;               //块数据更新，防止读取高低字节期间数据被刷新，保证数据一致性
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
    st = IMU_WriteReg(LSM6_CTRL9, &v, 1u);          //配置低通滤波
    if (st != HAL_OK) return st;

    st = IMU_ReadReg(LSM6_CTRL8, &v, 1u);           //先读取CTRL8里内容读到 v  -->  再去改动低2位  -->  低2位赋值0
    if (st != HAL_OK) return st;
    v = (uint8_t)((v & (uint8_t)~0x03u) | LSM6_CTRL8_FS4G);       //配置加速度计量程（CTRL8）
    st = IMU_WriteReg(LSM6_CTRL8, &v, 1u);  
    if (st != HAL_OK) return st;

    v = LSM6_CTRL6_FS2000;
    st = IMU_WriteReg(LSM6_CTRL6, &v, 1u);          //配置陀螺仪量程（CTRL6）
    if (st != HAL_OK) return st;

    v = 0x00u;                                  /* LPF1_G_EN=0，Qvar/AH 关闭 */
    st = IMU_WriteReg(LSM6_CTRL7, &v, 1u);
    if (st != HAL_OK) return st;

    /*  
    * INT1 输出加速度计数据就绪中断；
    * INT2 输出陀螺仪数据就绪中断。
    */
    v = LSM6_INT_DRDY_XL;                       /* INT1 -> XL DRDY */
    st = IMU_WriteReg(LSM6_INT1_CTRL, &v, 1u);
    if (st != HAL_OK) return st;

    v = LSM6_INT_DRDY_G;                        /* INT2 -> GY DRDY */
    st = IMU_WriteReg(LSM6_INT2_CTRL, &v, 1u);
    if (st != HAL_OK) return st;

    /*
    * CTRL1：加速度计 120 Hz 输出速率 + 高通滤波；
    * CTRL2：陀螺仪 120 Hz 输出速率 + 高通滤波。
    */
    v = LSM6_CTRL1_120HZ_HP;
    st = IMU_WriteReg(LSM6_CTRL1, &v, 1u);
    if (st != HAL_OK) return st;

    v = LSM6_CTRL2_120HZ_HP;
    st = IMU_WriteReg(LSM6_CTRL2, &v, 1u);
    if (st != HAL_OK) return st;

    HAL_Delay(50);                              /* 陀螺仪启动 Ton 最大 40ms */

    st = IMU_ReadReg(LSM6_CTRL1, rb, 8u);
    if (st != HAL_OK) return st;

    g_imu_diag[3] = rb[0];   // CTRL1
    g_imu_diag[4] = rb[1];   // CTRL2
    g_imu_diag[5] = rb[2];   // CTRL3
    g_imu_diag[6] = rb[5];   // CTRL6
    g_imu_diag[7] = rb[7];   // CTRL8

    //连续回读 CTRL1~CTRL8 并逐项校验配置是否真正写入成功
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

// 模式	CPOL	CPHA	空闲时 SCK	采样沿	STM32 HAL 对应宏
// Mode 0	0	0	低电平	第 1 沿（上升沿）	SPI_POLARITY_LOW + SPI_PHASE_1EDGE
// Mode 1	0	1	低电平	第 2 沿（下降沿）	SPI_POLARITY_LOW + SPI_PHASE_2EDGE
// Mode 2	1	0	高电平	第 1 沿（下降沿）	SPI_POLARITY_HIGH + SPI_PHASE_1EDGE
// Mode 3	1	1	高电平	第 2 沿（上升沿）	SPI_POLARITY_HIGH + SPI_PHASE_2EDGE


/* SPI Mode 3 探测 WHO_AM_I，且仅在 HAL_OK 时更新 g_imu_diag[0] */
HAL_StatusTypeDef IMU_Init(void)
{
    uint8_t id = 0;
    HAL_StatusTypeDef st = HAL_ERROR;
    uint32_t i;

    memset((void*)g_imu_diag, 0, sizeof(g_imu_diag));
    g_imu_diag[0] = 0xFFu;

    //初始化对应的引脚
    IMU_GPIO_Init();
    
    if (IMU_SPI_Init() != HAL_OK)
    {
        return HAL_ERROR;
    }

    //初始化SPI配置(5次机会，每次10ms)
    for (i = 0u; i < 5u; i++)
        {
            st = IMU_GetWhoAmI(&id);
            if (st == HAL_OK)
            {
                g_imu_diag[0] = id;
                if (id == LSM6_ID)
                {
                    break;
                }
            }
            HAL_Delay(10);
        }
    if ((st != HAL_OK) || (id != LSM6_ID))
        {
            //进这个if 就报错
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

    //小端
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

/* 等待 STATUS_REG 中数据就绪（DRDY, Data Ready）状态位（带超时） */
// IMU_WaitDrdy(mask) 反复读 STATUS_REG，直到 mask 指定的 DRDY 位全部置位；最多轮询 100 次（约 100 ms）
static HAL_StatusTypeDef IMU_WaitDrdy(uint8_t mask)
{
    uint8_t sr = 0;
    uint32_t i;

    for (i = 0; i < 100u; i++)
    {
        if (IMU_ReadReg(LSM6_STATUS_REG, &sr, 1u) != HAL_OK) return HAL_ERROR;
        if ((sr & mask) == mask) return HAL_OK;     //mask 中要求的所有位都已置 1。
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

// /* 等 DRDY 丢 1 帧后取 IMU_ST_SAMPLES 帧平均（乘灵敏度换算） */
// static HAL_StatusTypeDef IMU_ReadAvg(uint8_t start_reg, uint8_t mask, float scale, float avg[3])
// {
//     HAL_StatusTypeDef st;
//     int16_t raw[3];
//     int i, j;

//     st = IMU_WaitDrdy(mask);
//     if (st != HAL_OK) return st;
//     st = IMU_ReadAxisRaw(start_reg, raw);       /* 丢弃残留帧 */
//     if (st != HAL_OK) return st;

//     for (j = 0; j < 3; j++) avg[j] = 0.0f;
//     for (i = 0; i < (int)IMU_ST_SAMPLES; i++)
//     {
//         st = IMU_WaitDrdy(mask);
//         if (st != HAL_OK) return st;
//         st = IMU_ReadAxisRaw(start_reg, raw);
//         if (st != HAL_OK) return st;
//         for (j = 0; j < 3; j++) avg[j] += (float)raw[j] * scale;
//     }
//     for (j = 0; j < 3; j++) avg[j] /= (float)IMU_ST_SAMPLES;
//     return HAL_OK;
// }

/* 3. IMU_Test：完整解码 SPI 模式号，并在失败时打印 CTRL 回读值便于排错 */
uint8_t IMU_Test(void)
{
    IMU_Data_t d;
    uint32_t cr1;
    uint32_t spi_mode;

    printf("\r\n[IMU_TEST] start...\r\n");
    

    //IMU_Fail 的诊断报告
    if (IMU_Init() != HAL_OK)
    {
        cr1 = SPI1->CR1;
        spi_mode = (((cr1 & SPI_CR1_CPOL) != 0u) ? 2u : 0u) |
                   (((cr1 & SPI_CR1_CPHA) != 0u) ? 1u : 0u);
        printf("[IMU_TEST] FAIL: init (WHO=0x%02X, expect 0x%02X, hal=%lu, err=0x%04lX, mode=%lu)\r\n",
               (unsigned)g_imu_diag[0], (unsigned)LSM6_ID,
               (unsigned long)g_imu_diag[1], (unsigned long)g_imu_diag[2],
               (unsigned long)spi_mode);
        printf("[IMU_TEST] diag CTRL1=%02lX CTRL2=%02lX CTRL3=%02lX CTRL6=%02lX CTRL8=%02lX\r\n",
               (unsigned long)g_imu_diag[3], (unsigned long)g_imu_diag[4],
               (unsigned long)g_imu_diag[5], (unsigned long)g_imu_diag[6],
               (unsigned long)g_imu_diag[7]);

        printf("[IMU_DIAG] PCLK2=%lu MODER=0x%08lX AFR0=0x%08lX CR1=0x%08lX\r\n",
        (unsigned long)HAL_RCC_GetPCLK2Freq(),
        (unsigned long)GPIOA->MODER,
        (unsigned long)GPIOA->AFR[0],
        (unsigned long)SPI1->CR1);
        return 0;
    }


    if (IMU_ReadData(&d) != HAL_OK)
    {
        printf("[IMU_TEST] FAIL: read data\r\n");
        return 0;
    }

    printf("[IMU_TEST] WHO=0x%02X A=[%+.3f %+.3f %+.3f]g G=[%+.2f %+.2f %+.2f]dps T=%.2fC\r\n",
           (unsigned)g_imu_diag[0], d.ax_g, d.ay_g, d.az_g,
           d.gx_dps, d.gy_dps, d.gz_dps, d.temp_c);
    printf("[IMU_TEST] PASS\r\n");

    return 1;
}