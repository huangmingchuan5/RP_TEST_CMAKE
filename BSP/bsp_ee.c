/**
 * @file    bsp_ee.c
 * @brief   
 * @author  残橘子
 */

#include "includes.h"
I2C_HandleTypeDef I2C_Handle;

static HAL_StatusTypeDef I2C_GPIO_Config(void);
static HAL_StatusTypeDef I2C_Mode_Config(void);
static uint32_t I2C_EE_WaitReady(uint32_t timeout_ms);
static void I2C_EE_BusClear(void);

/**
  * 上电后先做一次软件 9 时钟总线清理，防止 EEPROM 残留半字节把 SDA 拉低导致后续死锁
*/
static void I2C_EE_BusClear(void)
{
    GPIO_InitTypeDef g = {0};

    __HAL_RCC_I2C1_CLK_ENABLE();
    //软件硬复位
    __HAL_RCC_I2C1_FORCE_RESET();       //按下
    __HAL_RCC_I2C1_RELEASE_RESET();     //松开实现复位
    __HAL_RCC_GPIOB_CLK_ENABLE();

    //PB6 / PB7
    HAL_GPIO_WritePin(GPIOB, EEPROM_I2C_SCL_PIN | EEPROM_I2C_SDA_PIN, GPIO_PIN_SET);

    g.Pin   = EEPROM_I2C_SCL_PIN | EEPROM_I2C_SDA_PIN;
    g.Mode  = GPIO_MODE_OUTPUT_OD;
    g.Pull  = GPIO_PULLUP;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &g);

    for (int i = 0; i < 9; i++)
    {
        //读取PB7引脚为高电平 &&  大于2次都是高电平
        if ((HAL_GPIO_ReadPin(GPIOB, EEPROM_I2C_SDA_PIN) == GPIO_PIN_SET) && (i >= 1))
        {
            break;      //跳出循环
        }
        HAL_GPIO_WritePin(GPIOB, EEPROM_I2C_SCL_PIN, GPIO_PIN_RESET);   //PB7 -->  0
        HAL_Delay(1);
        HAL_GPIO_WritePin(GPIOB, EEPROM_I2C_SCL_PIN, GPIO_PIN_SET);     //PB7 -->  1
        HAL_Delay(1);
    }

    /* 手动 STOP：SCL 高电平下 SDA 由低变高 */
    HAL_GPIO_WritePin(GPIOB, EEPROM_I2C_SDA_PIN, GPIO_PIN_RESET);       //
    HAL_Delay(1);
    HAL_GPIO_WritePin(GPIOB, EEPROM_I2C_SCL_PIN, GPIO_PIN_SET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(GPIOB, EEPROM_I2C_SDA_PIN, GPIO_PIN_SET);
    HAL_Delay(1);
}

//配置GPIO
static HAL_StatusTypeDef I2C_GPIO_Config(void)
{
    GPIO_InitTypeDef g = {0};
    RCC_PeriphCLKInitTypeDef pc = {0};

    /* I2C1 内核时钟显式选 PCLK1 (80MHz)，与 Timing=0x10D19CE4 (100kHz) 匹配 */
    pc.PeriphClockSelection = RCC_PERIPHCLK_I2C1;
    pc.I2c1ClockSelection   = RCC_I2C1CLKSOURCE_PCLK1;
    if (HAL_RCCEx_PeriphCLKConfig(&pc) != HAL_OK)
    {
        return HAL_ERROR;
    }

    __HAL_RCC_I2C1_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    g.Pin       = EEPROM_I2C_SCL_PIN | EEPROM_I2C_SDA_PIN;
    g.Mode      = GPIO_MODE_AF_OD;
    g.Pull      = GPIO_NOPULL;             /* 依赖板上外部 4.7k 上拉 */
    g.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = EEPROM_I2C_AF;
    HAL_GPIO_Init(GPIOB, &g);
    return HAL_OK;
}

//配置I2C
static HAL_StatusTypeDef I2C_Mode_Config(void)
{
    I2C_Handle.Instance               = EEPROM_I2C;
    I2C_Handle.Init.Timing            = EEPROM_I2C_TIMING;
    I2C_Handle.Init.OwnAddress1       = 0;
    I2C_Handle.Init.AddressingMode    = I2C_ADDRESSINGMODE_7BIT;    //7位地址
    I2C_Handle.Init.DualAddressMode   = I2C_DUALADDRESS_DISABLE;    
    I2C_Handle.Init.OwnAddress2       = 0;
    I2C_Handle.Init.OwnAddress2Masks  = I2C_OA2_NOMASK;             
    I2C_Handle.Init.GeneralCallMode   = I2C_GENERALCALL_DISABLE;
    I2C_Handle.Init.NoStretchMode     = I2C_NOSTRETCH_DISABLE;

    I2C_Handle.State = HAL_I2C_STATE_RESET;
    if (HAL_I2C_Init(&I2C_Handle) != HAL_OK)
    {
        return HAL_ERROR;
    }
    if (HAL_I2CEx_ConfigAnalogFilter(&I2C_Handle, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
    {
        return HAL_ERROR;
    }
    if (HAL_I2CEx_ConfigDigitalFilter(&I2C_Handle, 0u) != HAL_OK)
    {
        return HAL_ERROR;
    }
    return HAL_OK;
}

//等待I2C1总线就绪
static uint32_t I2C_EE_WaitReady(uint32_t timeout_ms)
{
    uint32_t t0 = HAL_GetTick();
    while (HAL_I2C_IsDeviceReady(&I2C_Handle, EEPROM_ADDRESS, 1u, 5u) != HAL_OK)
    {
        if ((HAL_GetTick() - t0) > timeout_ms)
        {
            return (uint32_t)HAL_TIMEOUT;
        }
    }
    return (uint32_t)HAL_OK;
}

uint32_t I2C_EE_Init(void)
{
    HAL_Delay(10);                    /* 等电源稳定 / EEPROM POR 完成 */
    I2C_EE_BusClear();                      /* 先释放可能被拽低的 SDA */
    if (I2C_GPIO_Config() != HAL_OK)
    {
        return (uint32_t)HAL_ERROR;
    }
    if (I2C_Mode_Config() != HAL_OK)
    {
        return (uint32_t)HAL_ERROR;
    }
    return I2C_EE_WaitReady(EEPROM_READY_TIMEOUT_MS);       // TIMEOUT / OK
}

uint32_t I2C_EE_PageWrite(uint8_t *pBuffer, uint16_t WriteAddr, uint8_t NumByteToWrite)
{
    HAL_StatusTypeDef st;

    if ((pBuffer == NULL) || (NumByteToWrite == 0u) || (NumByteToWrite > EEPROM_PAGESIZE) ||
        ((WriteAddr + NumByteToWrite) > EEPROM_SIZE_BYTES) ||
        (((WriteAddr % EEPROM_PAGESIZE) + NumByteToWrite) > EEPROM_PAGESIZE))
    {
        return (uint32_t)HAL_ERROR;
    }

    st = HAL_I2C_Mem_Write(&I2C_Handle, EEPROM_ADDRESS, WriteAddr, MEM_ADDSIZE,
                           pBuffer, NumByteToWrite, EEPROM_TIMEOUT_MS);
    if (st != HAL_OK)
    {
        return (uint32_t)st;
    }
    return I2C_EE_WaitReady(EEPROM_READY_TIMEOUT_MS);  /* 等内部写周期 ACK */
}

//
uint32_t I2C_EE_ByteWrite(uint8_t *pBuffer, uint16_t WriteAddr)
{
    return I2C_EE_PageWrite(pBuffer, WriteAddr, 1u);
}

//连续写页
uint32_t I2C_EE_BufferWrite(uint8_t *pBuffer, uint16_t WriteAddr, uint16_t NumByteToWrite)
{
    uint32_t st = HAL_OK;
    uint16_t remain;

    if ((pBuffer == NULL) || (NumByteToWrite == 0u) ||
        (((uint32_t)WriteAddr + NumByteToWrite) > EEPROM_SIZE_BYTES))
    {
        return (uint32_t)HAL_ERROR;
    }

    /* 未页对齐先补齐当前页，再整页写，最后写余数 */
    if ((WriteAddr % EEPROM_PAGESIZE) != 0u)
    {
        uint16_t off = WriteAddr % EEPROM_PAGESIZE;                             //第一页写的起始点
        remain = EEPROM_PAGESIZE - off;                                         //对于本页还可以写的字节数
        uint16_t n = (NumByteToWrite < remain) ? NumByteToWrite : remain;       //判断 n为实际能写的
        st = I2C_EE_PageWrite(pBuffer, WriteAddr, (uint8_t)n);  
        if (st != HAL_OK) return st;
        WriteAddr += n;                //写地址前移 
        pBuffer += n;                  //读取地址前移
        NumByteToWrite -= n;           //剩余字节数减少
    }

    while (NumByteToWrite >= EEPROM_PAGESIZE)
    {
        st = I2C_EE_PageWrite(pBuffer, WriteAddr, (uint8_t)EEPROM_PAGESIZE);
        if (st != HAL_OK) return st;
        WriteAddr += EEPROM_PAGESIZE; pBuffer += EEPROM_PAGESIZE; NumByteToWrite -= EEPROM_PAGESIZE;
    }

    if (NumByteToWrite > 0u)
    {
        st = I2C_EE_PageWrite(pBuffer, WriteAddr, (uint8_t)NumByteToWrite);
    }
    return st;
}

uint32_t I2C_EE_BufferRead(uint8_t *pBuffer, uint16_t ReadAddr, uint16_t NumByteToRead)
{
    if ((pBuffer == NULL) || (NumByteToRead == 0u) ||
        (((uint32_t)ReadAddr + NumByteToRead) > EEPROM_SIZE_BYTES))
    {
        return (uint32_t)HAL_ERROR;
    }
    return (uint32_t)HAL_I2C_Mem_Read(&I2C_Handle, EEPROM_ADDRESS, ReadAddr, MEM_ADDSIZE,
                                      pBuffer, NumByteToRead, EEPROM_TIMEOUT_MS);
}



/* ======================= 测试参数 ======================= */
/* AT24C128：16KB、每页 64B。这里选 256B，会跨越 4 个 64B 页，
   顺便覆盖 I2C_EE_BufferWrite 的自动分页逻辑，避免只测单页"假通过"。 */
#define EEP_TEST_START_ADDR     0x0000u     /* 测试起始地址 */
#define EEP_TEST_DATA_SIZE      256u        /* 测试数据长度（= 4 × 64B 页） */

static uint8_t s_test_wr_buf[EEP_TEST_DATA_SIZE];
static uint8_t s_test_rd_buf[EEP_TEST_DATA_SIZE];

/**
  * @brief  I2C(AT24C128) 读写测试
  * @param  无
  * @retval 正常返回 1，不正常返回 0
 **/
uint8_t I2C_Test(void)
{
    uint16_t i;
    uint32_t st;

    /* ---------- 0. 初始化 ---------- */
    st = I2C_EE_Init();
    if (st != (uint32_t)HAL_OK)
    {
        printf("[TEST] I2C_EE_Init FAIL: %lu\r\n", (unsigned long)st);
        return 0;
    }

    /* ---------- 1. 填充测试数据 0x00, 0x01, ..., 0xFF ---------- */
    for (i = 0u; i < EEP_TEST_DATA_SIZE; i++)
    {
        s_test_wr_buf[i] = (uint8_t)i;
    }

    printf("\r\n[TEST] Data ReadIn (addr=0x%04X, len=%u):\r\n",
           EEP_TEST_START_ADDR, (unsigned)EEP_TEST_DATA_SIZE);
    for (i = 0u; i < EEP_TEST_DATA_SIZE; i++)
    {
        printf("0x%02X ", s_test_wr_buf[i]);
        if ((i % 16u) == 15u) printf("\r\n");
    }
    printf("\r\n");

    /* ---------- 2. 写入 EEPROM（BufferWrite 内部  自动分页  + 等写周期） ---------- */
    st = I2C_EE_BufferWrite(s_test_wr_buf, EEP_TEST_START_ADDR, EEP_TEST_DATA_SIZE);
    if (st != (uint32_t)HAL_OK)
    {
        printf("[TEST] BufferWrite FAIL: %lu\r\n", (unsigned long)st);
        return 0;
    }

    /* ---------- 3. 读回 EEPROM ---------- */
    st = I2C_EE_BufferRead(s_test_rd_buf, EEP_TEST_START_ADDR, EEP_TEST_DATA_SIZE);
    if (st != (uint32_t)HAL_OK)
    {
        printf("[TEST] BufferRead FAIL: %lu\r\n", (unsigned long)st);
        return 0;
    }

    /* ---------- 4. 逐字节比对 ---------- */
    printf("[TEST] Data ReadOut:\r\n");
    for (i = 0u; i < EEP_TEST_DATA_SIZE; i++)
    {
        printf("0x%02X ", s_test_rd_buf[i]);
        if ((i % 16u) == 15u) printf("\r\n");

        if (s_test_rd_buf[i] != s_test_wr_buf[i])
        {
            printf("\r\n[TEST] error: data different!!! @ 0x%04X, wr=0x%02X rd=0x%02X\r\n",
                   (unsigned)(EEP_TEST_START_ADDR + i),
                   s_test_wr_buf[i], s_test_rd_buf[i]);
            return 0;
        }
    }
    printf("\r\n");

    printf("[TEST] I2C(AT24C128) Test successfully!\r\n\r\n");
    return 1;
}


