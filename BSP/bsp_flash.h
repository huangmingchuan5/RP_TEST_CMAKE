/**
 * @file    bsp_flash.h
 * @author  残橘子
 * @brief   W25Q256JVEIQ (U301) NOR Flash 驱动接口（STM32L431VCTx / QUADSPI_BK1 单线模式）
 *
 * 原理图连接：
 *   CLK  -> PE10  QUADSPI_CLK     (AF10)
 *   NCS  -> PE11  QUADSPI_BK1_NCS (AF10，R304 10k 上拉到 +3V3_UNI)
 *   IO0  -> PE12  QUADSPI_BK1_IO0 (AF10，DI)
 *   IO1  -> PE13  QUADSPI_BK1_IO1 (AF10，DO)
 *   IO2  -> PE14  /WP         (GPIO 输出高，解除写保护)
 *   IO3  -> PE15  /HOLD//RESET (GPIO 输出高，解除 hold/reset)
 *   VCC  -> +3V3_UNI（C302 100nF 去耦），GND/EP 接地
 *
 * 模式：QUADSPI 间接读写、单线（标准 SPI）、Mode 0，80MHz/8 = 10MHz
 *       （03h 读上限 50MHz，其余指令 133MHz，手册 Rev G）
 * @note  HAL_QSPI_MODULE_ENABLED 未打开且按要求不改其它文件，故本模块
 *        直接操作 QUADSPI 寄存器；GPIO/外设自包含初始化，不依赖 CubeMX。
 *
 * 芯片要点（W25Q256JV）：
 *   - JEDEC ID (9Fh) = EF 40 19；32MB，24 位地址（FSIZE=24）
 *   - 页 256B、扇区 4KB；tPP<=3ms、tSE<=400ms、tPUW=5ms
 *   - 编程/擦除前需 Write Enable (06h)，轮询 SR1.BUSY 等待完成
 */
#ifndef BSP_FLASH_H
#define BSP_FLASH_H

#include "stm32l4xx_hal.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FLASH_CLK_GPIO_PORT         GPIOE
#define FLASH_CLK_PIN               GPIO_PIN_10

#define FLASH_NCS_GPIO_PORT         GPIOE
#define FLASH_NCS_PIN               GPIO_PIN_11

#define FLASH_IO0_GPIO_PORT         GPIOE
#define FLASH_IO0_PIN               GPIO_PIN_12

#define FLASH_IO1_GPIO_PORT         GPIOE
#define FLASH_IO1_PIN               GPIO_PIN_13

#define FLASH_IO2_GPIO_PORT         GPIOE
#define FLASH_IO2_PIN               GPIO_PIN_14   /* /WP */

#define FLASH_IO3_GPIO_PORT         GPIOE
#define FLASH_IO3_PIN               GPIO_PIN_15   /* /HOLD//RESET */

#define FLASH_QSPI_AF               GPIO_AF10_QUADSPI

/* JEDEC ID（9Fh 读回 3 字节） */
#define FLASH_JEDEC_MFR             0xEFu
#define FLASH_JEDEC_TYPE            0x40u
#define FLASH_JEDEC_CAP             0x19u

/* 容量与组织（W25Q 前缀，避免与 HAL 内部 flash 的 FLASH_PAGE_SIZE 重名） */
#define W25Q_SIZE_BYTES             0x2000000u    /* 32MB */
#define W25Q_PAGE_SIZE              256u
#define W25Q_SECTOR_SIZE            4096u

/* 指令集（W25Q256JV Rev G） */
#define FLASH_CMD_WREN          0x06u
#define FLASH_CMD_RDSR1         0x05u
#define FLASH_CMD_READ          0x03u
#define FLASH_CMD_PP            0x02u
#define FLASH_CMD_SE            0x20u
#define FLASH_CMD_RDID          0x9Fu

/* CCR 字段：单线、24 位地址、间接读/写 */
#define FLASH_CCR_IMODE_1L      (0x1u << QUADSPI_CCR_IMODE_Pos)
#define FLASH_CCR_ADMODE_1L     (0x1u << QUADSPI_CCR_ADMODE_Pos)
#define FLASH_CCR_ADSIZE_24B    (0x2u << QUADSPI_CCR_ADSIZE_Pos)
#define FLASH_CCR_DMODE_1L      (0x1u << QUADSPI_CCR_DMODE_Pos)
#define FLASH_CCR_FMODE_IW      (0x0u << QUADSPI_CCR_FMODE_Pos)
#define FLASH_CCR_FMODE_IR      (0x1u << QUADSPI_CCR_FMODE_Pos)

#define FLASH_CMD_TIMEOUT_MS    100u
#define FLASH_PP_TIMEOUT_MS     10u     /* tPP 最大 3ms，留裕量 */
#define FLASH_SE_TIMEOUT_MS     500u    /* tSE 最大 400ms，留裕量 */
#define FLASH_FIFO_CHUNK        32u     /* 读分块大小（流式收数，不受 FIFO 深度限制） */

/* 测试参数：sector0 为破坏性测试区（会擦除），仅空片/测试区可跑 */
#define FLASH_TEST_ADDR_A       0x000000u
#define FLASH_TEST_LEN          16u

/* 初始化：GPIO(PE10~PE15) + QUADSPI 寄存器配置（单线 Mode 0 @10MHz） */
HAL_StatusTypeDef FLASH_Init(void);

/* 读 JEDEC ID（3 字节：EF 40 19） */
HAL_StatusTypeDef FLASH_ReadID(uint8_t id[3]);

/* 读状态寄存器 1（bit0=BUSY，bit1=WEL） */
HAL_StatusTypeDef FLASH_ReadStatus(uint8_t *sr1);

/* 写使能（06h），编程/擦除前必须调用 */
HAL_StatusTypeDef FLASH_WriteEnable(void);

/* 轮询 SR1.BUSY 直到清零，带超时 */
HAL_StatusTypeDef FLASH_WaitBusy(uint32_t timeout_ms);

/* 读数据（03h，任意长度，内部分块 + 流式收数；L431 FIFO 仅 16B） */
HAL_StatusTypeDef FLASH_Read(uint32_t addr, uint8_t *buf, uint32_t len);

/* 页编程（02h）：len 1~256 且不跨页；内部 WREN + 等 BUSY */
HAL_StatusTypeDef FLASH_PageProgram(uint32_t addr, const uint8_t *buf,
                                    uint32_t len);

/* 连续写：自动按 256B 页拆分（同 bsp_ee 的 BufferWrite 风格） */
HAL_StatusTypeDef FLASH_BufferWrite(uint32_t addr, const uint8_t *buf,
                                    uint32_t len);

/* 扇区擦除（20h，4KB 对齐）；内部 WREN + 等 BUSY */
HAL_StatusTypeDef FLASH_SectorErase(uint32_t addr);

/* 上电快速测试：ID + 擦除 sector0 + 16B 写读校验。
 * 注意：会擦除 0x000000 扇区，仅可在空片/测试区运行；PASS 返回 1 */
uint8_t FLASH_Test(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_FLASH_H */
