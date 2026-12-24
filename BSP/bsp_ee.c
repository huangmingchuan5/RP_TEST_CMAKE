#include "stm32l4xx_hal.h"
#include "bsp_ee.h"
#include <string.h>

/*
 * AT24C128 I2C EEPROM 精简驱动（自包含 I2C1 PB6/PB7，100kHz）
 * 所有读写接口返回 HAL 状态码：HAL_OK(0) 成功，其它见 HAL_StatusTypeDef
 */
I2C_HandleTypeDef I2C_Handle;
volatile uint32_t g_ee_diag[8];   /* 供调试/SWD 查看：[0]=init [1]=wr1 [2]=rd1 [3]=wr2 [4]=rd2 [5]=总结果 [6]=ErrCode */

static void I2C_GPIO_Config(void);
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
    __HAL_I2C_DISABLE(&I2C_Handle);
    __HAL_RCC_I2C1_FORCE_RESET();
    __HAL_RCC_I2C1_RELEASE_RESET();

    __HAL_RCC_GPIOB_CLK_ENABLE();
    HAL_GPIO_WritePin(GPIOB, EEPROM_I2C_SCL_PIN | EEPROM_I2C_SDA_PIN, GPIO_PIN_SET);

    g.Pin   = EEPROM_I2C_SCL_PIN | EEPROM_I2C_SDA_PIN;
    g.Mode  = GPIO_MODE_OUTPUT_OD;
    g.Pull  = GPIO_PULLUP;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &g);

    for (int i = 0; i < 9; i++)
    {
        if ((HAL_GPIO_ReadPin(GPIOB, EEPROM_I2C_SDA_PIN) == GPIO_PIN_SET) && (i >= 1))
        {
            break;
        }
        HAL_GPIO_WritePin(GPIOB, EEPROM_I2C_SCL_PIN, GPIO_PIN_RESET);
        HAL_Delay(1);
        HAL_GPIO_WritePin(GPIOB, EEPROM_I2C_SCL_PIN, GPIO_PIN_SET);
        HAL_Delay(1);
    }

    /* 手动 STOP：SCL 高电平下 SDA 由低变高 */
    HAL_GPIO_WritePin(GPIOB, EEPROM_I2C_SDA_PIN, GPIO_PIN_RESET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(GPIOB, EEPROM_I2C_SCL_PIN, GPIO_PIN_SET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(GPIOB, EEPROM_I2C_SDA_PIN, GPIO_PIN_SET);
    HAL_Delay(1);
}

static void I2C_GPIO_Config(void)
{
    GPIO_InitTypeDef g = {0};
    RCC_PeriphCLKInitTypeDef pc = {0};

    /* I2C1 内核时钟显式选 PCLK1 (80MHz)，与 Timing=0x10D19CE4 (100kHz) 匹配 */
    pc.PeriphClockSelection = RCC_PERIPHCLK_I2C1;
    pc.I2c1ClockSelection   = RCC_I2C1CLKSOURCE_PCLK1;
    if (HAL_RCCEx_PeriphCLKConfig(&pc) != HAL_OK)
    {
        Error_Handler();
    }

    __HAL_RCC_I2C1_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    g.Pin       = EEPROM_I2C_SCL_PIN | EEPROM_I2C_SDA_PIN;
    g.Mode      = GPIO_MODE_AF_OD;
    g.Pull      = GPIO_NOPULL;             /* 依赖板上外部 4.7k 上拉 */
    g.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = EEPROM_I2C_AF;
    HAL_GPIO_Init(GPIOB, &g);
}

static HAL_StatusTypeDef I2C_Mode_Config(void)
{
    I2C_Handle.Instance               = EEPROM_I2C;
    I2C_Handle.Init.Timing            = EEPROM_I2C_TIMING;
    I2C_Handle.Init.OwnAddress1       = 0;
    I2C_Handle.Init.AddressingMode    = I2C_ADDRESSINGMODE_7BIT;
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
    I2C_EE_BusClear();                /* 先释放可能被拽低的 SDA */
    I2C_GPIO_Config();
    if (I2C_Mode_Config() != HAL_OK)
    {
        return (uint32_t)HAL_ERROR;
    }
    return I2C_EE_WaitReady(EEPROM_READY_TIMEOUT_MS);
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

uint32_t I2C_EE_ByteWrite(uint8_t *pBuffer, uint16_t WriteAddr)
{
    return I2C_EE_PageWrite(pBuffer, WriteAddr, 1u);
}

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
        uint16_t off = WriteAddr % EEPROM_PAGESIZE;
        remain = EEPROM_PAGESIZE - off;
        uint16_t n = (NumByteToWrite < remain) ? NumByteToWrite : remain;
        st = I2C_EE_PageWrite(pBuffer, WriteAddr, (uint8_t)n);
        if (st != HAL_OK) return st;
        WriteAddr += n; pBuffer += n; NumByteToWrite -= n;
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

static void EE_PrintBuf(const char *tag, uint8_t *buf, uint16_t n)
{
    printf("%s", tag);
    for (uint16_t i = 0; i < n; i++)
    {
        printf("0x%02X ", buf[i]);
    }
    printf("\r\n");
}

/**
  * 精简 EEPROM 测试：
  *   测试1：0x0000 写读 32 字节（基本读写）
  *   测试2：0x003C 写读 16 字节（跨 64B 页边界：60~63 -> 64~75）
  * 返回值：1 = 全部通过，0 = 失败（各阶段状态码存 g_ee_diag）
  */
uint8_t I2C_Test(void)
{
    uint8_t tx1[32], rx1[32];
    uint8_t tx2[16], rx2[16];
    uint32_t si, w1, r1, w2, r2;

    for (int i = 0; i < 32; i++) tx1[i] = (uint8_t)i;
    for (int i = 0; i < 16; i++) tx2[i] = (uint8_t)(0x80 + i);
    memset(rx1, 0, sizeof(rx1));
    memset(rx2, 0, sizeof(rx2));

    si = I2C_EE_Init();
    g_ee_diag[0] = si;
    printf("[EE] I2C_EE_Init st = %lu (%s)\r\n",
           (unsigned long)si, si == HAL_OK ? "OK" : "FAIL");

    if (si != HAL_OK)
    {
        printf("[EE] 初始化无应答! Err=0x%lX SCL=%d SDA=%d (请查 EEPROM 供电引脚电压)\r\n",
               (unsigned long)HAL_I2C_GetError(&I2C_Handle),
               HAL_GPIO_ReadPin(GPIOB, EEPROM_I2C_SCL_PIN),
               HAL_GPIO_ReadPin(GPIOB, EEPROM_I2C_SDA_PIN));
        g_ee_diag[5] = 0;
        g_ee_diag[6] = HAL_I2C_GetError(&I2C_Handle);
        return 0u;
    }

    w1 = I2C_EE_BufferWrite(tx1, 0x0000, 32);
    r1 = (w1 == HAL_OK) ? I2C_EE_BufferRead(rx1, 0x0000, 32) : (uint32_t)HAL_ERROR;

    w2 = I2C_EE_BufferWrite(tx2, 0x003C, 16);
    r2 = (w2 == HAL_OK) ? I2C_EE_BufferRead(rx2, 0x003C, 16) : (uint32_t)HAL_ERROR;

    g_ee_diag[1] = w1; g_ee_diag[2] = r1;
    g_ee_diag[3] = w2; g_ee_diag[4] = r2;

    printf("[EE] Test1 @0x0000  st(w/r)=%lu/%lu\r\n", (unsigned long)w1, (unsigned long)r1);
    EE_PrintBuf("  Write: ", tx1, 32);
    EE_PrintBuf("  Read : ", rx1, 32);

    printf("[EE] Test2 @0x003C(跨页) st(w/r)=%lu/%lu\r\n", (unsigned long)w2, (unsigned long)r2);
    EE_PrintBuf("  Write: ", tx2, 16);
    EE_PrintBuf("  Read : ", rx2, 16);

    uint8_t ok = (w1 == HAL_OK) && (r1 == HAL_OK) && (w2 == HAL_OK) && (r2 == HAL_OK) &&
                 (memcmp(tx1, rx1, 32) == 0) && (memcmp(tx2, rx2, 16) == 0);

    printf("[EE] RESULT: %s\r\n", ok ? "PASS" : "FAIL");
    g_ee_diag[5] = ok;
    g_ee_diag[6] = HAL_I2C_GetError(&I2C_Handle);
    return ok;
}
