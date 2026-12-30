/**
 * @file    bsp_sd_app.h
 * @brief   SD 卡 FileX 应用层接口（由安富莱 gd_app_sd.c 适配 STM32L431）
 */
#ifndef __BSP_SD_APP_H
#define __BSP_SD_APP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void ViewRootDir(void);
void ReadFile(uint8_t *_path);
void ReadFileData(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_SD_APP_H */
