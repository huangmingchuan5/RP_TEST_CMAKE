# RP_TEST_CMAKE

基于 `RP_BASE_CMAKE`（STM32L431VCTx，已测通配置）整理的工程：
CMake + GCC + Ninja + **ThreadX 6.4.0 + FileX 6.4.0 + NetXDUO 6.4.0**（Cortex-M4 GNU 端口），
包含已测通的 LED/按键/串口与 AT24C128C EEPROM BSP 代码。

## 基本信息

| 项目 | 内容 |
|---|---|
| MCU | STM32L431VCTx (Cortex-M4F, 256KB Flash, 48KB SRAM + 16KB SRAM2 @0x10000000) |
| 工具链 | arm-none-eabi-gcc 15.3 + CMake + Ninja（`-mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard`） |
| HAL | STM32L4xx HAL + CMSIS（Drivers/，与 RP_BASE_CMAKE 同一套） |
| 时钟 | MSI 4MHz → PLL → SYSCLK 80MHz（与 RP_BASE_CMAKE 一致） |
| 调试串口 | USART1 PA9(TX) / PA10(RX)，115200-8-N-1（`platform/board_init.h` 的 `DEBUG_UART_BAUDRATE`） |

## 目录结构

```
RP_TEST_CMAKE/
├── APP/main.c              最小应用：System_Init -> LED/KEY 初始化 -> 按键翻转 LED + 串口打印
├── BSP/                    已测板级代码（L4 HAL）
│   ├── BSP_KEY.c/.h        Key_GPIO_Config() / Key_Scan()，PA0 输入
│   ├── BSP_LED.c/.h        LED_GPIO_Config() / LED_ON / LED_OFF / LED_TOGGLE，PA2 低电平点亮
│   └── bsp_ee.c/.h         空壳，待实现
├── platform/
│   ├── board_init.c/.h     System_Init(): HAL_Init / 时钟 80MHz / 3V3 电源开关 GPIO /
│   │                       USART1 115200 / SysTick_Handler(HAL_IncTick) / Error_Handler
│   ├── system_stm32l4xx.c  CMSIS 系统初始化
│   ├── stm32l4xx_hal_conf.h
│   ├── syscalls.c sysmem.c newlib-nano 系统调用
│   ├── retarget.c          printf -> __io_putchar -> HAL_UART_Transmit(&debug_uart_handle)
│   └── gcc_compat.h        Keil 关键字兼容（__packed）
├── Drivers/                CMSIS + STM32L4xx_HAL_Driver（来自 RP_BASE_CMAKE）
├── startup_stm32l431xx.s   GCC 启动文件
├── STM32L431VCTX_FLASH.ld  链接脚本（FLASH 256K / RAM 48K / SRAM2 16K）
├── cmake/gcc-arm-none-eabi.cmake
├── flash / flash-reset     OpenOCD 烧录（DAPLink + stm32l4x.cfg）
├── run.sh / CMakePresets.json / .vscode
```

## 构建与烧录

```bash
./run.sh          # 生成 build/RP_TEST_CMAKE.elf / .bin / .hex
./run.sh flash    # 编译并用 OpenOCD(DAPLink) 烧录
```

当前产物：FLASH 约 27 KB / 256 KB，RAM 约 2.5 KB / 48 KB。
新增业务 `.c` 直接放 `APP/` 或 `BSP/`，CMake 自动收集，无需改 CMakeLists。

## 初始化顺序（platform/board_init.c）

1. `HAL_Init()`：SysTick 1ms（`HAL_Delay` / `HAL_GetTick` 直接用），NVIC 优先级分组 4
2. `SystemClock_Config()`：`HAL_PWREx_ControlVoltageScaling(SCALE1)` + MSI+PLL → 80MHz
   （与 RP_BASE_CMAKE/Core/Src/main.c 参数一致）
3. `Board_Power_Init()`：PB2(3V3_UNI) 低、PE7(3V3_RTC) 低、PE8(3V3_WIFI) 高
   （与原 `Core/Src/gpio.c` 的 `MX_GPIO_Init` 一致）
4. `DebugUart_Init(115200)`：USART1 PA9/PA10 AF7

`SysTick_Handler()` 在 `board_init.c` 中实现（调用 `HAL_IncTick()`），未使用 CubeMX 的 `stm32l4xx_it.c`。

## 说明

- H743 版本保留在 git tag `h743-clean`（commit `8be59c0`），需要时 `git checkout h743-clean` 可取回；
  本工程已切到 L431：去掉 ThreadX/NetXDUO/FileX/Lua/cJSON 与 H7 HAL/启动/链接脚本。
- `BSP` 的引脚与极性沿用 RP_BASE_CMAKE 已测配置：KEY=PA0（按下为 1）、LED=PA2（低电平点亮）。

## 后续添加外设（I2C / SPI / TIM / ADC ...）

1. **打开 HAL 模块**：在 `platform/stm32l4xx_hal_conf.h` 中取消对应 `HAL_xxx_MODULE_ENABLED` 的注释。
   当前已默认打开：I2C、SPI、TIM、LPTIM、ADC、DAC、IWDG、WWDG、RTC、CRC、USART、SMBUS、EXTI
   （连同原有的 UART/GPIO/DMA/RCC/PWR/FLASH/CORTEX）。
2. **HAL 源文件无需再改 CMake**：`CMakeLists.txt` 已自动收集
   `Drivers/STM32L4xx_HAL_Driver/Src/stm32l4xx_hal*.c`（排除 `*_template.c`）；
   未启用的模块编译为空文件，不占 Flash，实际用到的函数才链接进来（`--gc-sections`）。
3. **业务驱动放 `BSP/` 或 `platform/`、应用放 `APP/`**：三者都是自动 glob，新增 `.c` 不用改 CMakeLists。
4. **外设 MSP 初始化要自己写**：本工程不用 CubeMX 的 `*_hal_msp.c`，时钟/GPIO/AF/NVIC 配置
   直接在驱动初始化函数里写（参考 `platform/board_init.c` 的 `DebugUart_Init()`），
   或实现 `HAL_xxx_MspInit()` 弱函数回调。

示例：I2C1 EEPROM（AT24C128C）驱动 `BSP/bsp_ee.c` 即按“自配置”方式编写：
不依赖 CubeMX 的 `i2c.c/.h`，在 `I2C_EE_Init()` 内自行完成 GPIO/AF4、时钟源(PCLK1)、
Timing（100kHz @ PCLK1=80MHz → `0x10D19CE4`）、模拟滤波，并提供句柄 `I2C_Handle`。

## ThreadX / FileX / NetXDUO 移植说明（2026-12-23）

### 目录与构建

- `ThreadX/common` + `ThreadX/ports/cortex_m4/gnu`（Cortex-M4 GNU 端口，来自官方 threadx `v6.4.0_rel`）
  - `tx_initialize_low_level.S` 已改：向量表 `_vectors → g_pfnVectors`，`SYSTEM_CLOCK=80MHz`，
    SysTick 节拍 1000Hz（1ms，与 `rtos_config/tx_user.h` 的 `TX_TIMER_TICKS_PER_SECOND=1000` 一致）。
- `NetXDUO/common` + `NetXDUO/ports/cortex_m4/gnu/inc/nx_port.h`（官方 netxduo `v6.4.0_rel`），
  用户配置 `rtos_config/nx_user.h`：当前定义 `NX_DISABLE_IPV6` 节省 Flash/RAM（保留 IPv4/ARP/ICMP/UDP/TCP）。
- `Filex/common` + `Filex/ports/cortex_m4/gnu/inc/fx_port.h`（包含 `ports/generic/inc/fx_port.h`），
  配置 `rtos_config/fx_user.h`。FileX 自带的 RAM 盘驱动 `_fx_ram_driver` 在 `Filex/common/src/fx_ram_driver.c`。
- `cmake/rtos_libs.cmake`：三个独立静态库 `threadx`、`netxduo`、`filex`，
  `threadx` 被另外两个库以 PUBLIC 依赖（共享 `tx_port.h` 路径与 `TX_INCLUDE_USER_DEFINE_FILE`），
  应用 `main.c` 无需手动加头文件路径/宏，链接顺序由 CMake 管理。
- 链接脚本 `STM32L431VCTX_FLASH.ld`：
  - 新增 `__RAM_segment_used_end__ = _ebss`（ThreadX `tx_initialize_low_level` 需要）；
  - `_Min_Stack_Size` 调整为 `0x1000`（MSP 中断栈）；
  - 新增 `.sram2` 段映射到 16KB `SRAM2 (0x10000000)`，FileX 的 16KB RAM 盘放这里不占主 RAM。

### 时基 / SysTick / FPU（`platform/board_init.c`）

- **SysTick 归 ThreadX**：删除了 `board_init.c` 里的 `HAL_IncTick` 版 `SysTick_Handler`；
  `HAL_InitTick` 重写为空操作返回 `HAL_OK`（防止 `HAL_Init()`/`HAL_RCC_ClockConfig()` 偷开 SysTick）。
- **HAL 延时/时基**：`HAL_Delay` 用 DWT 忙等（启动前消抖与启动后都能用）；`HAL_GetTick` 在内核启动前用 DWT，
  内核启动后用 `_tx_time_get()`。
- `System_Init()` 开头显式开启 FPU（`SCB->CPACR`）与 DWT `CYCCNT`。

### 当前 main.c 的运行流程

`main()`：`System_Init()` → LED/KEY 初始化 → 打印启动信息 → `tx_kernel_enter()`。
`tx_application_define()`：`fx_system_initialize()`、`nx_system_initialize()`、创建 8KB NetX 包池、创建启动任务。
`AppTaskStart()`（优先级 5，栈 4KB）：
1. FileX 自测：16KB RAM 盘格式化(FAT12) → 打开 → 创建 `RPTEST.TXT` → 写入 → 重开读回校验；
2. NetXDUO 自测：创建 IPv4 接口 `192.168.1.100`（UDP/TCP 使能，占位网卡驱动），UDP socket 绑定 `12345` 端口，
   向本机 IP 发包走 NetX 内部回环并收回来做内容校验；
3. 进入按键翻转 LED 循环（10ms 睡眠让出 CPU）。

自测结果同时存于全局变量 `g_filex_test_pass` / `g_netx_test_pass`（1=通过），串口 115200 也会打印 `PASS`。
资源参考（Debug -O0）：FLASH 约 109KB / 256KB，主 RAM 约 36.7KB / 48KB，SRAM2 16KB（RAM 盘）。

### 接真实硬件还需要做的（后续）

1. **NetXDUO 接外网**：STM32L431 片上**没有以太网 MAC**，必须外挂网卡：
   - SPI 以太网芯片（W5500 / ENC28J60）→ 写 NetXDUO 驱动（处理 `NX_LINK_*` 命令，收发包时
     调用 `nx_packet_allocate` 填充后通过 `nx_ip_packet_receive` 上交协议栈），把 `App_Net_Placeholder_Driver`
     换成真驱动，需要 ARP 时调用 `nx_arp_enable`（并准备 ARP 缓存内存）。
   - 串口 ESP32 / 4G → NetXDUO PPP 驱动，或直接用模块自身协议栈。
2. **FileX 接存储卡/Flash**：`_fx_ram_driver` 只是内存盘，断电数据消失；换 SD 卡（SPI 模式，L431 无专用 SDIO）
   或外部 Flash 时，把介质驱动的读/写扇区替换进 `fx_media_driver_request` 即可，上层 `fx_file_*` 完全不变。
3. **EEPROM 注意**：`bsp_ee.c` 使用 `HAL_Delay`（现为 DWT 忙等，内核中同样可用）；如 EEPROM 与 RTC 共享 I2C1
   多任务访问，需自行加互斥保护（可用 `TX_MUTEX`）。

4. 参考编译体积：Debug(-O0) 下已链接 FLASH≈109KB；若用 Release(`-Os`) 可进一步减小，腾出更多空间加 TCP 应用。
