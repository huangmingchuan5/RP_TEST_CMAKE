# RP_TEST_CMAKE 更新进度

## 2026-12-31
- 新增 `BSP/bsp_audio.c/.h`：VS1063A-L 音频编解码驱动（SPI3 PB3/PB4/PB5 + PA15 XCS、PB9 XDCS、PB8 DREQ、PE0 XRESET，12.288MHz 晶振），含 SCI 控制、正弦测试与录音读取。
- 新增 `BSP/bsp_lora.c/.h`：A39C-T400A22S1a 无线串口驱动（USART2 PD5/PD6 + PD3/PD4 MD0/MD1、PD1 AUX、PD7 NRST），含版本自检、模式切换、定点/透传发送。
- `BSP/bsp_flash.c/.h`：指令/CCR/超时/测试宏从 .c 移到 .h，补充寄存器级注释。
- `APP/main.c`：启用 `AppTaskSD`（`fx_system_initialize()` + `BSP_SD_Init()` 测试任务，优先级 10，栈 4KB）；`BSP/bsp_power.c` 简化三路电源为上电后统一拉低导通；`flash` 切回 ST-LINK（SWD）配置。
- `BSP/bsp_imu.c`：注释整理，`IMU_ReadAvg` 相关轮询路径停用。
- 构建验证：编译通过（`bsp_imu.c` 有 2 个未使用函数警告），FLASH 65952 B / RAM 26472 B。

## 2026-12-30
- `BSP/bsp_power.c`：改为分路延时上电（先 RTC/WIFI、再 UNI），避免多路同时上电浪涌拉垮 3V3 触发 BOR；`platform/board_init.c` 调整 `HAL_Init()` 与 `POWER_Init()` 顺序。
- `BSP/bsp_imu.c/.h`：补齐 LSM6DSV32X 寄存器宏定义，精简 `IMU_Test()`（WHO_AM_I 诊断 + 单次读数据）。
- `BSP/bsp_sdio_sd.c`：`fx_stm32_sd_driver` 增加带超时的 `fx_sd_wait_ready()`，`FX_DRIVER_INIT` 兜底初始化 SDMMC；新增 `BSP/bsp_sd_app.c`（FileX 根目录/文件读写应用）；`rtos_config/fx_user.h` 设 `FX_MAX_SECTOR_CACHE 4` 省约 8KB RAM。
- `APP/main.c`：提前调用 `POWER_Init()`，增加初始化失败打印，调整任务优先级与 20ms 外设上电稳定延时，预留 `AppTaskSD`。
- 构建验证：独立目录干净编译通过，FLASH 56472 B / RAM 21568 B。

## 2026-12-29
- `BSP/bsp_imu.c`：移除 `IMU_GPIO_Init()` 中 PB2 断电再上电动作（消除 UNI 轨浪涌导致的整机复位），`IMU_ReadReg/IMU_WriteReg` 恢复单次 `HAL_SPI_TransmitReceive` 连续帧，新增 SPI Mode 3 / Mode 0 自动探测与诊断打印，`IMU_Test()` 简化为最小流程。
- `BSP/bsp_flash.c/.h`：`FLASH_Test()` 简化为 Init + JEDEC ID 校验 + 擦除 sector0 + 16B 写读比对，清理冗余测试缓冲区与跨页用例。
- BSP 各驱动统一补充 `@author` 注释头；新增 `BSP/bsp_sd_app.h` 并纳入 `BSP/includes.h`。

## 2026-12-28
- 新增 `BSP/bsp_flash.c/.h`：W25Q256JVEIQ（32MB NOR Flash）驱动，QUADSPI_BK1 单线模式（PE10–PE15，10MHz，直接操作寄存器），含 JEDEC ID、读/页编程/扇区擦除与 `FLASH_Test()`（破坏性，擦除 sector0/1）。
- 新增 `BSP/bsp_sdio_sd.c/.h`：SD 卡底层驱动（SDMMC1 4 线，PC8–PC12 / PD2，PC7 卡检测），含阻塞/DMA 读写、擦除与 FileX `fx_stm32_sd_driver` 适配。
- `BSP/bsp_imu.c/.h`：重写 LSM6DSV32X 驱动（SPI1 Mode 3，2.5MHz，XL ±4g@120Hz / GY ±2000dps@120Hz），提供 `IMU_Init` / `IMU_ReadData` / `IMU_SelfTest` / `IMU_Test`。
- `APP/main.c`：新增 `AppTaskIMU`(7) 与 `AppTaskFlash`(8) 测试任务；`BSP/includes.h` 汇总新驱动与 ThreadX 头文件，`platform/board_init.c` 改为引用 `includes.h`。
- 构建配置：开启 `HAL_SD_MODULE_ENABLED`，`CMakeLists.txt` 纳入 `stm32l4xx_ll_sdmmc.c`；`BSP/bsp_rtc.c` 温度打印 `°C` 改为 `C`。
- 构建验证：编译通过，FLASH 58408 B / RAM 22144 B。

## 2026-12-27
- `BSP/bsp_rtc.c/.h`：完善 DS3231MZ 外部 RTC 驱动（I2C2 PB10/PB11 100kHz、PE9 EXTI 闹钟中断、时间/日期/闹钟/温度、`RTC_Test()` 自测）。
- `APP/main.c`：接入 `AppTaskRTC` 任务（优先级 6），上电执行 `RTC_Test()`，之后每秒读取并打印时间/日期。
- 合并提交公司 RP_TEST v2 同步内容：新增 `bsp_sys`/`bsp_power`/`bsp_imu`/`includes.h`，`BSP_KEY`/`BSP_LED` 改名 `bsp_key`/`bsp_led`，`bsp_uart` 统一为 `USART1_Init()`/`huart1`，`bsp_ee` 三组动态数据 `I2C_Test()`，`platform` 精简为 GCC 适配层。
- 工程推送至 GitHub `huangmingchuan5/RP_TEST_CMAKE`（替换原 `RP_BASE_CMAKE` 仓库内容并更名）。
- 构建验证：`./run.sh` 全量编译 0 error 0 warning，FLASH 44792 B / RAM 16808 B。

## 2026-12-26
- 新增 `BSP/bsp_rtc.c/.h`：DS3231MZ 外部 RTC 驱动，固定 `RTC_I2C_TIMING=0x10D19CE4U`（PCLK1 80MHz → 100kHz），补 `hi2c2` 定义与 `EXTI9_5_IRQHandler`，新增线程安全的 `RTC_AlarmTakeFlag()` 与 `RTC_Test()` 自测。
- 烧录配置 `flash` 更新为野火 DAP（CMSIS-DAP，100kHz），ST-LINK 配置保留注释备用。
- 新增 `skill/embedded-stm32-coding-standard`（STM32/ThreadX 编码规范文档）。
- 构建验证：`./run.sh` 通过，FLASH 38096 B / RAM 14488 B。

## 2026-12-25
- 同步：
  - 新增 `BSP/bsp_sys.c/.h`（`SystemClock_Config()` 80MHz）、`BSP/bsp_power.c/.h`（`POWER_Init()` 低电平导通 PB2/PE7/PE8）、`BSP/bsp_imu.c/.h`（LSM6DSV32X）、`BSP/includes.h`。
  - `BSP_KEY`/`BSP_LED` 改名 `bsp_key`/`bsp_led`；`Key_Scan(GPIOx, PIN)` 消抖后确认；`bsp_uart` 改为 `USART1_Init()`/`huart1`；`bsp_ee` 同步三组动态数据 `I2C_Test()`（0x0000 32B / 0x003C 跨页 16B / 0x2000 16B）。
  - `APP/main.c` 改为多任务：`AppTaskStart`(3) / `AppTaskKey`(4) / `AppTaskEE`(5)，串口命令 `e/l/s/h`，EEPROM 掉电计数（0x0100 魔数 + 0x0104 计数），2s 心跳。
  - `platform/board_init.c` 精简为 GCC 平台层（FPU + DWT，DWT 版 `HAL_Delay`/`HAL_GetTick`），删除 `platform/includes.h`。
- 构建验证：`./run.sh` 通过，FLASH 40336 B / RAM 14008 B；烧录校验通过，串口功能正常。

## 2026-12-24
- EEPROM 联调修正：电源开关改为低电平导通，三路电源拉低后加 50ms 延时等待供电与 EEPROM 上电稳定。
- `BSP/bsp_ee.c/.h` 精简：上电延时 + 9 时钟 BusClear 清 SDA 粘连 + 外设初始化 + ACK 检测；`I2C_Test()` 改为 0x0000 32B 与 0x003C 跨页 16B 两组写读校验，输出 Write/Read 行与 RESULT: PASS/FAIL，结果存 `g_ee_diag[8]`。
- `APP/main.c` 精简为单 ThreadX 任务：上电执行一次测试，之后每 2s 打印，按 PA0 按键重跑测试。
- 构建验证：FLASH 38232 B / RAM 9536 B，烧录校验通过。

## 2026-12-23
- 新建 RP_TEST_CMAKE（由 DiagnosticBoard_V0.02 转 CMake/GCC），清理原业务代码，保留最小 APP/BSP/platform 框架。
- 适配 STM32L431VCTx：切换 L4 HAL/CMSIS、MSI+PLL 80MHz、电源轨 GPIO、USART1 115200；自动收集 HAL 源文件并开启常用 HAL 模块（I2C/SPI/TIM/ADC/DAC/IWDG/WWDG/RTC/CRC/USART/SMBUS/EXTI/LPTIM）。
- `BSP/bsp_ee.c/.h`：AT24C128 EEPROM 驱动（I2C1 PB6/PB7，100kHz Timing `0x10D19CE4`，自配置，不依赖 CubeMX 生成文件），页写/跨页拆分、越界校验、有界等待返回 HAL 状态码。
- 移植 ThreadX 6.4.0 + FileX 6.4.0 + NetXDUO 6.4.0（Cortex-M4 GNU 端口）：SysTick 归 ThreadX（1ms）、DWT 时基、FPU 使能、SRAM2 16KB RAM 盘段，含 RAM 盘与 Loopback UDP 自测。
- 构建验证：`./run.sh` 0 error 0 warning，FLASH 109076 B / RAM 36704 B。
