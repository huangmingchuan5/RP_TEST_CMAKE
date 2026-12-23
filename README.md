# RP_TEST_CMAKE

基于 `D:/PROJECTS_OF_COMPANY/DiagnosticBoard_V0.02_20250923` 改造的**干净** STM32H743 基础工程：
只保留 CMake/GCC 工具链、HAL 与 RTOS 中间件、以及从 `RP_BASE_CMAKE` 迁移并已测通的
按键/LED 最小业务。原厂业务代码（gd_app、gd_bsp、旧 bsp 驱动、字体、SEGGER 等）已全部清除。

## 基本信息

| 项目 | 内容 |
|---|---|
| MCU | STM32H743XIHx (Cortex-M7, 400MHz, 2MB Flash, 1MB RAM) |
| 工具链 | arm-none-eabi-gcc 15.3 + CMake + Ninja |
| 中间件 | ThreadX 6.4.0 / NetXDUO 6.4.0 / FileX 6.4.0 / Lua 5.4.6 / cJSON（已配置，默认未启动内核） |
| 调试串口 | USART1 PA9(TX) / PA10(RX)，115200-8-N-1（`platform/board_init.h` 的 `DEBUG_UART_BAUDRATE`） |

## 目录结构

```
RP_TEST_CMAKE/
├── APP/main.c              最小应用：上电初始化 -> 按键(PA0)翻转 LED(PA2)
├── BSP/                    从 RP_BASE_CMAKE 迁移的已测板级代码（已适配 H7 HAL）
│   ├── BSP_KEY.c/.h        Key_GPIO_Config() / Key_Scan()
│   ├── BSP_LED.c/.h        LED_GPIO_Config() / LED_ON / LED_OFF / LED_TOGGLE
│   └── bsp_ee.c/.h         空壳，待实现
├── platform/               平台适配层
│   ├── board_init.c/.h     System_Init(): MPU / Cache / 时钟 400MHz / DWT 延时 / 调试串口
│   ├── syscalls.c sysmem.c newlib-nano 系统调用
│   ├── retarget.c          printf -> __io_putchar -> HAL_UART_Transmit(&debug_uart_handle)
│   ├── gcc_compat.h        Keil 关键字兼容（__packed）
│   ├── stm32h7xx_hal_conf.h / tx_user.h  原工程配置文件（从 User/ 保留）
├── cmake/{gcc-arm-none-eabi.cmake, sources.cmake}
├── Libraries/ ThreadX/ NetXDUO/ Filex/ Lua/ cJSON/   第三方库（原样）
├── startup_stm32h743xx.s   GCC 启动文件
├── STM32H743XIHx_FLASH.ld  链接脚本（FLASH 2MB / RAM_D1 0x24000000 / .RAM3 @0x30040000）
├── run.sh / flash / flash-reset / CMakePresets.json / .vscode
└── tools/gen_sources.py    重新从 Keil uvprojx 生成 cmake/sources.cmake
```

## 构建

```bash
./run.sh          # 生成 build/RP_TEST_CMAKE.elf / .bin / .hex
./run.sh flash    # 编译并用 OpenOCD(DAPLink) 烧录
```

新增业务 `.c` 直接放 `APP/` 或 `BSP/`，CMake 会自动收集并重新配置，无需改 CMakeLists。

## 关键说明

1. **时钟/MPU**：`platform/board_init.c` 取自原 `User/bsp/bsp.c` 的 `System_Init()`：
   HSE 25MHz → PLL → 400MHz（HCLK 200MHz，APB 100MHz）；MPU 将 AXI SRAM 与 0x30040000
   DMA 描述符区设为 non-cacheable；L1 I/D Cache 使能。
2. **延时**：`HAL_Delay` / `HAL_GetTick` 改为 DWT 周期计数器实现（`HAL_InitTick` 为空 stub），
   不占用 SysTick；SysTick/PendSV 向量仍指向 ThreadX GNU 端口，后续调用 `tx_kernel_enter()`
   即可直接启用 RTOS。
3. **原厂业务代码清除范围**：删除整个 `User/`（gd_app、gd_bsp、bsp、gd_netxduo、segger、
   cot_led、fonts、app/main.c 等）与 `Doc/`、`platform/stubs.c`；只保留 `stm32h7xx_hal_conf.h`
   与 `tx_user.h` 到 `platform/`。
4. **第三方库适配改动**（共 2 处）：
   - `Libraries/.../stm32h7xx_hal_rtc.c`：删除原厂加的 `#include "includes.h"` 和 2 行 `log_debug`
   - `cmake/sources.cmake`：不再编译依赖原厂 PHY/SDIO/includes.h 的端口驱动
     （`nx_stm32_eth_driver.c`、`fx_stm32_sdio_driver.c`）；NetXDUO/FileX 核心仍全部编译
5. **引脚提醒**：`BSP_LED`(PA2)、`BSP_KEY`(PA0) 沿用 L431 板定义，请按 H743 板原理图核对。
6. **重新生成源清单**：`python tools/gen_sources.py "<uvprojx路径>"`（仅第三方库，User/ 业务不收录）。
