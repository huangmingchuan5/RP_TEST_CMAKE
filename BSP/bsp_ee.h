#ifndef __I2C_EE_H
#define __I2C_EE_H

#include "main.h"
#include "stm32l4xx_hal.h"
#include <stdio.h>

/* AT24C128C 每页 64 字节，总容量 128Kbit = 16KB，字地址 16 位：0x0000 ~ 0x3FFF */
#define EEPROM_PAGESIZE             64u
#define EEPROM_SIZE_BYTES           16384u
#define EEPROM_MAX_ADDR             0x3FFFu

/* I2C1 强制复位宏（STM32L4 HAL） */
#define EEPROM_I2C_FORCE_RESET()      __HAL_RCC_I2C1_FORCE_RESET()
#define EEPROM_I2C_RELEASE_RESET()    __HAL_RCC_I2C1_RELEASE_RESET()

/* I2C1 接口：PB6 = SCL，PB7 = SDA，AF4（对应原理图） */
#define EEPROM_I2C                          I2C1
#define EEPROM_I2C_CLK_ENABLE()             __HAL_RCC_I2C1_CLK_ENABLE()

#define EEPROM_I2C_SCL_PIN                  GPIO_PIN_6
#define EEPROM_I2C_SCL_GPIO_PORT            GPIOB
#define EEPROM_I2C_SCL_GPIO_CLK_ENABLE()    __HAL_RCC_GPIOB_CLK_ENABLE()
#define EEPROM_I2C_SCL_AF                   GPIO_AF4_I2C1

#define EEPROM_I2C_SDA_PIN                  GPIO_PIN_7
#define EEPROM_I2C_SDA_GPIO_PORT            GPIOB
#define EEPROM_I2C_SDA_GPIO_CLK_ENABLE()    __HAL_RCC_GPIOB_CLK_ENABLE()
#define EEPROM_I2C_SDA_AF                   GPIO_AF4_I2C1

/* I2C1 速度：PCLK1 = 80MHz 时 Timing = 0x10D19CE4 -> Standard Mode 100kHz
 *   若以后改动时钟使 PCLK1 != 80MHz，必须按新频率重新生成 Timing 值！ */
#define EEPROM_I2C_TIMING_100K_80M          0x10D19CE4u

/* 超时参数（单位 ms） */
#define I2Cx_TIMEOUT_MAX                    300u    /* 单次 HAL 轮询超时 */
#define EEPROM_READY_TIMEOUT_MS             20u     /* 写周期 ACK 轮询总超时（AT24C128C tWR max 5ms） */
#define EEPROM_WRITE_TIMEOUT_MS             100u    /* 一次页写传输超时 */
#define EEPROM_READ_TIMEOUT_MS              1000u   /* 一次读取传输超时 */

/* 信息输出 */
#define EEPROM_DEBUG_ON                     0

#define EEPROM_INFO(fmt, arg...)            printf("<<-EEPROM-INFO->> " fmt "\n", ##arg)
#define EEPROM_ERROR(fmt, arg...)           printf("<<-EEPROM-ERROR->> " fmt "\n", ##arg)
#define EEPROM_DEBUG(fmt, arg...)           do { \
                                                if (EEPROM_DEBUG_ON) \
                                                    printf("<<-EEPROM-DEBUG->> [%d]" fmt "\n", __LINE__, ##arg); \
                                            } while (0)

/*
 * AT24C128C 器件地址（原理图 A2=A1=A0=GND，WP=GND 允许写）：
 *   写：0xA0，读：0xA1（HAL 的 DevAddress 要的就是这种未右移的 8 位地址）
 */
#define EEPROM_ADDRESS                      0xA0u
#define EEPROM_ADDRESS_READ                 0xA1u

#define MEM_ADDSIZE                         I2C_MEMADD_SIZE_16BIT

extern I2C_HandleTypeDef I2C_Handle;

/* 返回值均为 HAL 状态码：HAL_OK(0) 成功，其它见 HAL_StatusTypeDef */
uint32_t I2C_EE_Init(void);
uint32_t I2C_EE_ByteWrite(uint8_t *pBuffer, uint16_t WriteAddr);
uint32_t I2C_EE_PageWrite(uint8_t *pBuffer, uint16_t WriteAddr, uint8_t NumByteToWrite);
uint32_t I2C_EE_BufferWrite(uint8_t *pBuffer, uint16_t WriteAddr, uint16_t NumByteToWrite);
uint32_t I2C_EE_BufferRead(uint8_t *pBuffer, uint16_t ReadAddr, uint16_t NumByteToRead);

#endif /* __I2C_EE_H */
