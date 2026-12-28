/**
 * @file    bsp_sdio_sd.h
 * @brief   SD 卡底层驱动接口（STM32L431VCTx / SDMMC1 4 线，源自安富莱 bsp_sdio_sd.c 模板）
 *
 * 引脚：PC8=D0，PC9=D1，PC10=D2，PC11=D3，PC12=CK，PD2=CMD（AF12）
 *       PC7=SD_DETECT（卡座 pin9 DET，经 R305 10k 接入，内部上拉，低电平=插卡）
 */
#ifndef __BSP_SDIO_SD_H
#define __BSP_SDIO_SD_H

#include "stm32l4xx_hal.h"
#include "fx_api.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 卡检测引脚（PC7，低电平=插入） */
#define SD_DETECT_GPIO_PORT      GPIOC
#define SD_DETECT_PIN            GPIO_PIN_7

/* 卡检测状态 */
#define SD_PRESENT               1
#define SD_NOT_PRESENT           0

/* 驱动返回状态 */
#define MSD_OK                   0
#define MSD_ERROR                1
#define MSD_ERROR_SD_NOT_PRESENT 2

/* 卡传输状态 */
#define SD_TRANSFER_OK           0
#define SD_TRANSFER_BUSY         1

/* 卡信息（直接沿用 HAL 定义，保持 BSP_SD_GetCardInfo 接口不变） */
typedef HAL_SD_CardInfoTypeDef BSP_SD_CardInfo;

extern SD_HandleTypeDef uSdHandle;

uint8_t BSP_SD_Init(void);
uint8_t BSP_SD_DeInit(void);
uint8_t BSP_SD_ITConfig(void);
uint8_t BSP_SD_IsDetected(void);

uint8_t BSP_SD_ReadBlocks(uint32_t *pData, uint32_t ReadAddr,
                          uint32_t NumOfBlocks, uint32_t Timeout);
uint8_t BSP_SD_WriteBlocks(uint32_t *pData, uint32_t WriteAddr,
                           uint32_t NumOfBlocks, uint32_t Timeout);
uint8_t BSP_SD_ReadBlocks_DMA(uint32_t *pData, uint32_t ReadAddr,
                              uint32_t NumOfBlocks);
uint8_t BSP_SD_WriteBlocks_DMA(uint32_t *pData, uint32_t WriteAddr,
                               uint32_t NumOfBlocks);
uint8_t BSP_SD_Erase(uint32_t StartAddr, uint32_t EndAddr);
uint8_t BSP_SD_GetCardState(void);
void    BSP_SD_GetCardInfo(BSP_SD_CardInfo *CardInfo);

void BSP_SD_MspInit(SD_HandleTypeDef *hsd, void *Params);
void BSP_SD_MspDeInit(SD_HandleTypeDef *hsd, void *Params);
void BSP_SD_AbortCallback(void);
void BSP_SD_WriteCpltCallback(void);
void BSP_SD_ReadCpltCallback(void);
void BSP_SD_ErrorCallback(void);
void BSP_SD_DriveTransciver_1_8V_Callback(FlagStatus status);

/* FileX 驱动回调：fx_media_open() 时作为驱动函数传入 */
VOID fx_stm32_sd_driver(FX_MEDIA *media_ptr);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_SDIO_SD_H */
