#ifndef __I2C_EE_H
#define __I2C_EE_H

#include "main.h"
#include "stm32l4xx_hal.h"
#include <stdio.h>

/* AT24C128：16KB，每页 64B，16 位字地址 0x0000~0x3FFF，A0/A1/A2 接地 -> 8 位写地址 0xA0 */
#define EEPROM_PAGESIZE        64u
#define EEPROM_SIZE_BYTES      16384u
#define EEPROM_ADDRESS         0xA0u
#define MEM_ADDSIZE            I2C_MEMADD_SIZE_16BIT

/* I2C1：PB6=SCL / PB7=SDA，AF4，PCLK1=80MHz 下 Timing=0x10D19CE4 -> 100kHz */
#define EEPROM_I2C                I2C1
#define EEPROM_I2C_SCL_PIN        GPIO_PIN_6
#define EEPROM_I2C_SDA_PIN        GPIO_PIN_7
#define EEPROM_I2C_SCL_GPIO_PORT  GPIOB
#define EEPROM_I2C_SDA_GPIO_PORT  GPIOB
#define EEPROM_I2C_AF             GPIO_AF4_I2C1
#define EEPROM_I2C_TIMING         0x10D19CE4u

#define EEPROM_TIMEOUT_MS         100u
#define EEPROM_READY_TIMEOUT_MS   20u

extern I2C_HandleTypeDef I2C_Handle;

/* 测试诊断结果（方便串口或调试器/SWD 直接查看） */
extern volatile uint32_t g_ee_diag[8];

uint32_t I2C_EE_Init(void);
uint32_t I2C_EE_ByteWrite(uint8_t *pBuffer, uint16_t WriteAddr);
uint32_t I2C_EE_PageWrite(uint8_t *pBuffer, uint16_t WriteAddr, uint8_t NumByteToWrite);
uint32_t I2C_EE_BufferWrite(uint8_t *pBuffer, uint16_t WriteAddr, uint16_t NumByteToWrite);
uint32_t I2C_EE_BufferRead(uint8_t *pBuffer, uint16_t ReadAddr, uint16_t NumByteToRead);

/* 精简测试：返回 1=全部通过，0=失败；细节同时打印到串口并存入 g_ee_diag */
uint8_t I2C_Test(void);

#endif /* __I2C_EE_H */
