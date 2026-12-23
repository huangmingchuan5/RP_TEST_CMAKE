#include "stm32l4xx_hal.h"
#include "bsp_ee.h"
#include "i2c.h"

/*
 * 说明：
 *   - I2C1 外设初始化统一走 platform/i2c.c 的 MX_I2C1_Init() / HAL_I2C_MspInit()，
 *     本文件只使用其全局句柄 hi2c1，不再维护第二套 I2C_Handle 与 GPIO 配置。
 *   - 所有对外接口返回 HAL 状态码（HAL_OK / HAL_ERROR / HAL_TIMEOUT / HAL_BUSY）。
 */

/* 等待 EEPROM 内部写周期结束（ACK 轮询），带总超时，避免死等 */
static uint32_t I2C_EE_WaitReady(uint32_t timeout_ms)
{
    uint32_t tickstart = HAL_GetTick();

    while (HAL_I2C_IsDeviceReady(&hi2c1, EEPROM_ADDRESS, 1u, I2Cx_TIMEOUT_MAX) != HAL_OK)
    {
        if ((HAL_GetTick() - tickstart) > timeout_ms)
        {
            return (uint32_t)HAL_TIMEOUT;
        }
    }
    return (uint32_t)HAL_OK;
}

/**
  * @brief  I2C EEPROM(AT24C128C) 初始化
  * @param  无
  * @retval HAL_OK 成功；HAL_TIMEOUT 器件无应答
  */
uint32_t I2C_EE_Init(void)
{
    /* I2C1：PB6=SCL / PB7=SDA，AF4，Timing 0x10D19CE4（见 platform/i2c.c） */
    MX_I2C1_Init();

    /* 确认器件在线 */
    return I2C_EE_WaitReady(EEPROM_READY_TIMEOUT_MS);
}

/**
  * @brief   将缓冲区中的数据写到 I2C EEPROM 中
  *          （内部自动处理页边界拆分，单次调用可跨任意页；任意地址/长度均可）
  * @param   pBuffer        源缓冲区指针
  * @param   WriteAddr      写入起始地址 0x0000 ~ 0x3FFF
  * @param   NumByteToWrite 写入字节数
  * @retval  HAL 状态码
  */
uint32_t I2C_EE_BufferWrite(uint8_t *pBuffer, uint16_t WriteAddr, uint16_t NumByteToWrite)
{
    uint32_t status = HAL_OK;
    uint16_t offset_in_page;
    uint16_t page_remain;
    uint16_t n;

    if ((pBuffer == NULL) || (NumByteToWrite == 0u) ||
        (((uint32_t)WriteAddr + (uint32_t)NumByteToWrite) > EEPROM_SIZE_BYTES))
    {
        return (uint32_t)HAL_ERROR;
    }

    /* 1. 起始地址未页对齐：先写满当前页剩余空间 */
    offset_in_page = (uint16_t)(WriteAddr % EEPROM_PAGESIZE);
    if (offset_in_page != 0u)
    {
        page_remain = (uint16_t)(EEPROM_PAGESIZE - offset_in_page);
        n = (NumByteToWrite < page_remain) ? NumByteToWrite : page_remain;

        status = I2C_EE_PageWrite(pBuffer, WriteAddr, (uint8_t)n);
        if (status != (uint32_t)HAL_OK)
        {
            return status;
        }
        WriteAddr      += n;
        pBuffer        += n;
        NumByteToWrite -= n;
    }

    /* 2. 整页写入 */
    while (NumByteToWrite >= EEPROM_PAGESIZE)
    {
        status = I2C_EE_PageWrite(pBuffer, WriteAddr, (uint8_t)EEPROM_PAGESIZE);
        if (status != (uint32_t)HAL_OK)
        {
            return status;
        }
        WriteAddr      += EEPROM_PAGESIZE;
        pBuffer        += EEPROM_PAGESIZE;
        NumByteToWrite -= EEPROM_PAGESIZE;
    }

    /* 3. 余下不足一页的部分 */
    if (NumByteToWrite > 0u)
    {
        status = I2C_EE_PageWrite(pBuffer, WriteAddr, (uint8_t)NumByteToWrite);
    }

    return status;
}

/**
  * @brief   写一个字节到 EEPROM
  * @param   pBuffer   数据指针
  * @param   WriteAddr 写入地址
  * @retval  HAL 状态码
  */
uint32_t I2C_EE_ByteWrite(uint8_t *pBuffer, uint16_t WriteAddr)
{
    return I2C_EE_PageWrite(pBuffer, WriteAddr, 1u);
}

/**
  * @brief   页写入（一次 I2C 传输最多 EEPROM_PAGESIZE=64 字节，且不能跨页）
  * @param   pBuffer        源缓冲区指针
  * @param   WriteAddr      写入起始地址
  * @param   NumByteToWrite 写入字节数（1 ~ EEPROM_PAGESIZE）
  * @retval  HAL 状态码
  */
uint32_t I2C_EE_PageWrite(uint8_t *pBuffer, uint16_t WriteAddr, uint8_t NumByteToWrite)
{
    HAL_StatusTypeDef status;

    if ((pBuffer == NULL) || (NumByteToWrite == 0u) || (NumByteToWrite > EEPROM_PAGESIZE) ||
        ((WriteAddr + NumByteToWrite) > EEPROM_SIZE_BYTES) ||
        ((WriteAddr % EEPROM_PAGESIZE) + NumByteToWrite > EEPROM_PAGESIZE))
    {
        return (uint32_t)HAL_ERROR;
    }

    status = HAL_I2C_Mem_Write(&hi2c1, EEPROM_ADDRESS, WriteAddr, MEM_ADDSIZE,
                               pBuffer, NumByteToWrite, EEPROM_WRITE_TIMEOUT_MS);
    if (status != HAL_OK)
    {
        return (uint32_t)status;
    }

    /* 等待 EEPROM 内部写周期结束（ACK 轮询），带超时 */
    return I2C_EE_WaitReady(EEPROM_READY_TIMEOUT_MS);
}

/**
  * @brief   从 EEPROM 读取一块数据（可跨任意页）
  * @param   pBuffer      接收缓冲区指针
  * @param   ReadAddr     读取起始地址
  * @param   NumByteToRead 读取字节数
  * @retval  HAL 状态码
  */
uint32_t I2C_EE_BufferRead(uint8_t *pBuffer, uint16_t ReadAddr, uint16_t NumByteToRead)
{
    HAL_StatusTypeDef status;

    if ((pBuffer == NULL) || (NumByteToRead == 0u) ||
        (((uint32_t)ReadAddr + (uint32_t)NumByteToRead) > EEPROM_SIZE_BYTES))
    {
        return (uint32_t)HAL_ERROR;
    }

    status = HAL_I2C_Mem_Read(&hi2c1, EEPROM_ADDRESS, ReadAddr, MEM_ADDSIZE,
                              pBuffer, NumByteToRead, EEPROM_READ_TIMEOUT_MS);
    return (uint32_t)status;
}

/*********************************************END OF FILE**********************/
