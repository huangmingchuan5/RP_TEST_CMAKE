/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : FMC.h
  * Description        : This file provides code for the configuration
  *                      of the FMC peripheral.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __FMC_H
#define __FMC_H
#ifdef __cplusplus
 extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "includes.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

extern SRAM_HandleTypeDef hsram1;

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

void MX_FMC_Init(void);
void HAL_SRAM_MspInit(SRAM_HandleTypeDef* hsram);
void HAL_SRAM_MspDeInit(SRAM_HandleTypeDef* hsram);

/* USER CODE BEGIN Prototypes */
#define FPGA_REG0_BASE			((uint32_t)(0x60000000))
#define FPGA_REG1_BASE			((uint32_t)(0x60020000))
#define FPGA_REG2_BASE			((uint32_t)(0x60040000))
#define FPGA_REG3_BASE			((uint32_t)(0x60060000))
#define FPGA_REG4_BASE			((uint32_t)(0x60080000))
#define FPGA_REG5_BASE			((uint32_t)(0x600A0000))
#define FPGA_REG6_BASE			((uint32_t)(0x600C0000))
#define FPGA_REG7_BASE			((uint32_t)(0x600E0000))

#define FPGA_REG0						*(__IO uint32_t *)FPGA_REG0_BASE
#define FPGA_REG1						*(__IO uint32_t *)FPGA_REG1_BASE

uint32_t FPGA_RD_REG0(void);
void FPGA_WR_REG0(__IO uint32_t data);
/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif
#endif /*__FMC_H */

/**
  * @}
  */

/**
  * @}
  */
