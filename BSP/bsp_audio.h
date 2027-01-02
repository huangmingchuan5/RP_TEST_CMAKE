/**
 * @file    bsp_audio.h
 * @brief   VS1063A-L (U602) 音频接口，SPI3 / 12.288 MHz 晶振
 *
 * PB3=SCK，PB4=MISO，PB5=MOSI (AF6)，PA15=XCS，PB9=XDCS
 * PB8=DREQ，PE0=XRESET。使用 SWD，关闭占用 PB3 的 SWO 跟踪。
 * J804 只引出 L、R，两路分别对板上 GND 测量，勿把任一声道当作地线。
 * 由 main.c 在 PB2 拉低且 UNI 稳定后调用，单任务独占，不能在中断中调用。
 */
#ifndef BSP_AUDIO_H
#define BSP_AUDIO_H

#include "stm32l4xx_hal.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define AUDIO_XCS_PORT          GPIOA
#define AUDIO_XCS_PIN           GPIO_PIN_15
#define AUDIO_XDCS_PORT         GPIOB
#define AUDIO_XDCS_PIN          GPIO_PIN_9
#define AUDIO_DREQ_PORT         GPIOB
#define AUDIO_DREQ_PIN          GPIO_PIN_8
#define AUDIO_RST_PORT          GPIOE
#define AUDIO_RST_PIN           GPIO_PIN_0
#define AUDIO_SCK_PIN           GPIO_PIN_3
#define AUDIO_MISO_PIN          GPIO_PIN_4
#define AUDIO_MOSI_PIN          GPIO_PIN_5
#define AUDIO_SPI_AF            GPIO_AF6_SPI3

/* [0]SCI_STATUS [1]版本号（预期 6） [2]最近访问的 SCI 地址
 * [3]SPI ErrorCode [4]DREQ 超时次数 [5]最近可读取的录音字数 */
extern volatile uint32_t g_audio_diag[6];

HAL_StatusTypeDef AUDIO_Init(void);      /* 硬复位，退出 PE0 保持状态，进入播放待机 */
void AUDIO_Reset(void);                  /* 拉低 PE0 停机，不切断公共电源 */
uint8_t AUDIO_Test(void);                /* 初始化并验证版本、时钟寄存器，不发声 */
HAL_StatusTypeDef AUDIO_SineTest(uint16_t ms);  /* 1~1000 ms，1 kHz，结束后重新初始化 */
HAL_StatusTypeDef AUDIO_ReadReg(uint8_t reg, uint16_t *value);
HAL_StatusTypeDef AUDIO_WriteReg(uint8_t reg, uint16_t value);

/* 左右声道衰减各 0~254，步进 0.5 dB，数值越大越轻。初始 80 即 -40 dB。 */
HAL_StatusTypeDef AUDIO_SetVolume(uint8_t left, uint8_t right);

/* 播放时连续传入文件字节，内部按 DREQ 每次最多发送 32 字节。
 * 流结束时调用 PlayEnd，FLAC 传 1，普通 MP3/WAV 传 0。中途异常可用 Init 重新开始。 */
HAL_StatusTypeDef AUDIO_SendData(const uint8_t *data, uint16_t len);
HAL_StatusTypeDef AUDIO_PlayEnd(uint8_t flac);

/* J801 差分麦克风，ROM 编码器，目标 16 kHz 单声道 16 位 PCM，不带 WAV 头。
 * Start 后循环 Read，建议每次 512 字节，及时取完，空闲等待不超过 10 ms。
 * Stop 发出结束请求后仍需循环 Read，直至 IsRecording 为 0，最后一次数据也要处理。
 * Read 的 capacity、*actual 均以字节计：一般每次偶数个字节，仅奇数长度录音收尾时
 * 会额外返回最后 1 字节；暂时无数据时返回 HAL_OK 和 0。
 * 收尾按手册 11.6.2 读 endFillByte 并向其写 0，完成后复位，重新 Init 才能再录音或播放。
 * 驱动不操作 FileX，不会创建或覆盖文件。 */
HAL_StatusTypeDef AUDIO_RecordStart(void);
HAL_StatusTypeDef AUDIO_RecordRead(uint8_t *buf, uint16_t capacity, uint16_t *actual);
HAL_StatusTypeDef AUDIO_RecordStop(void);
uint8_t AUDIO_IsRecording(void);

#ifdef __cplusplus
}
#endif
#endif /* BSP_AUDIO_H */
