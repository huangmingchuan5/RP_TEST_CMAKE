/**
 * @file    bsp_lora.h
 * @brief   A39C-T400A22S1a (U402) 无线串口，STM32L431VCT6 / USART2
 *
 * PD5 -> RXD，PD6 <- TXD，PD3 -> MD0，PD4 -> MD1
 * PD1 <- AUX，PD7 -> NRST（开漏，R401 上拉）。R712 常供电，不操作 PB2。
 * 发射前确认实物天线连接。图中 U402 的 ANT 第 19 脚标为 NC。
 * 由一个任务管理，初始化、模式切换和发送均在任务中调用。
 */
#ifndef BSP_LORA_H
#define BSP_LORA_H

#include "stm32l4xx_hal.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LORA_GPIO_PORT         GPIOD
#define LORA_AUX_PIN           GPIO_PIN_1
#define LORA_MD0_PIN           GPIO_PIN_3
#define LORA_MD1_PIN           GPIO_PIN_4
#define LORA_TX_PIN            GPIO_PIN_5
#define LORA_RX_PIN            GPIO_PIN_6
#define LORA_NRST_PIN          GPIO_PIN_7
#define LORA_UART_AF           GPIO_AF7_USART2
#ifndef LORA_BAUDRATE
#define LORA_BAUDRATE          9600u   /* 正常模式，与模块保存的串口参数一致，8N1 */
#endif

typedef enum
{
    LORA_MODE_NORMAL = 0,              /* MD0=1 MD1=0 */
    LORA_MODE_CONFIG,                  /* MD0=0 MD1=0，固定 9600 8N1 */
    LORA_MODE_SLEEP                    /* MD0=1 MD1=1 */
} LORA_Mode_t;

/* [0]接收字节 [1]环形缓冲丢字节 [2]串口错误次数 [3]最近错误位
 * [4]当前模式（异常时 0xFF） [5]AUX 超时次数 */
extern volatile uint32_t g_lora_diag[6];
extern char g_lora_version[64];

HAL_StatusTypeDef LORA_Init(void);     /* 硬复位并进入正常工作状态 */
HAL_StatusTypeDef LORA_SetMode(LORA_Mode_t mode);  /* 切换时清空接收队列 */
uint8_t LORA_IsReady(void);

/* 串口发送完成不代表无线对端已收到。正常模式保留模块原有空口参数。
 * 配置模式下发送的是原始二进制命令，调用者负责协议。 */
HAL_StatusTypeDef LORA_SendData(const uint8_t *data, uint16_t len);
/* 中断接收，任务非阻塞取出最多 size 字节，返回实际数量，不自动补零或分帧。 */
uint16_t LORA_ReadData(uint8_t *buf, uint16_t size);
uint16_t LORA_Available(void);
void LORA_FlushRx(void);

/* 上电自检代替 Init 调用，读版本并恢复正常模式。返回 1 表示识别到 A39 应答。 */
uint8_t LORA_Test(void);

#ifdef __cplusplus
}
#endif
#endif /* BSP_LORA_H */
