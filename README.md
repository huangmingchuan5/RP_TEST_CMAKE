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
| 调试串口 | USART1 PA9(TX) / PA10(RX)，115200-8-N-1（`BSP/bsp_uart.h` 的 `DEBUG_UART_BAUDRATE`，句柄 `huart1`） |

## 目录结构

```
RP_TEST_CMAKE/               （BSP/ 与 APP/main.c 与公司 Keil 工程 RP_TEST/L431 保持一致）
├── APP/main.c              v2 测试应用：EEPROM 综合测试 + 掉电计数 + 按键翻转 LED + 串口命令交互
├── BSP/                    板级驱动（L4 HAL，自配置，不依赖 CubeMX 生成文件）
│   ├── includes.h          BSP 头文件汇总（stm32l4xx_hal / tx_api / stdio / string / math + 各 bsp_*.h）
│   ├── bsp_sys.c/.h        SystemClock_Config()：MSI 4MHz -> PLL -> 80MHz
│   ├── bsp_power.c/.h      POWER_Init()：PB2(3V3_UNI) / PE7(3V3_RTC) / PE8(3V3_WIFI) 低电平导通
│   ├── bsp_uart.c/.h       USART1_Init() / huart1：调试串口 PA9 TX / PA10 RX，115200-8-N-1
│   ├── bsp_key.c/.h        Key_GPIO_Config() / Key_Scan(GPIOx,PIN)，PA0 输入，高电平有效
│   ├── bsp_led.c/.h        LED_GPIO_Config() / LED_ON / LED_OFF / LED_TOGGLE，PA2 低电平点亮
│   ├── bsp_ee.c/.h         AT24C128 EEPROM（I2C1 PB6/PB7，100kHz）：读写 API + I2C_Test() 三项综合测试
│   └── bsp_imu.c/.h        LSM6DSV32X（SPI1 PA1/PA6/PA7 + CS PA4）：寄存器读写 / 数据读取 / 自测
├── platform/               GCC 平台适配层（与 Keil AC6/MicroLIB 的差异只在这里）
│   ├── board_init.c/.h     System_Init(): FPU 使能 + DWT 计数 + HAL_Init；DWT 版 HAL_Delay / HAL_GetTick
│   ├── system_stm32l4xx.c  CMSIS 系统初始化
│   ├── stm32l4xx_hal_conf.h
│   ├── syscalls.c sysmem.c newlib-nano 系统调用
│   ├── retarget.c          printf -> __io_putchar -> HAL_UART_Transmit(&huart1)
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

当前产物（Debug -O0）：FLASH 约 40 KB / 256 KB，RAM 约 14 KB / 48 KB。
新增业务 `.c` 直接放 `APP/` 或 `BSP/`，CMake 自动收集，无需改 CMakeLists。

## 初始化顺序（main.c + BSP + platform）

与公司 Keil 工程 `Project/MDK-ARM(AC6)/L431/main.c` 一致：

1. `System_Init()`（platform/board_init.c）：使能 FPU → DWT 计数器 → `HAL_Init()`（NVIC 分组 4，`HAL_InitTick` 为空操作）
2. `SystemClock_Config()`（BSP/bsp_sys.c）：`HAL_PWREx_ControlVoltageScaling(SCALE1)` + MSI+PLL → 80MHz
3. `USART1_Init()`（BSP/bsp_uart.c）：USART1 PA9/PA10 AF7，115200-8-N-1，句柄 `huart1`
4. `tx_kernel_enter()` → `tx_application_define()` 创建 `AppTaskStart`（优先级 3）
5. `AppTaskStart`：`POWER_Init()`（PB2/PE7/PE8 拉低导通）→ LED/KEY 初始化 → 20ms 后创建
   `AppTaskKey`（优先级 4）与 `AppTaskEE`（优先级 5）

`SysTick_Handler()` 由 ThreadX 的 `tx_initialize_low_level.S` 提供（1ms 节拍），本工程不再用 `HAL_IncTick`。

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
   直接在驱动初始化函数里写（参考 `BSP/bsp_uart.c` 的 `USART1_Init()`），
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

### 当前 main.c 的运行流程（v2，2026-12-25 与公司 Keil 工程同步）

`main()`：`System_Init()` → `SystemClock_Config()` → `USART1_Init()` → 打印 banner/帮助 → `tx_kernel_enter()`。
`tx_application_define()`：仅创建启动任务 `AppTaskStart`（优先级 3）。
`AppTaskStart()`：`POWER_Init()` → LED/KEY 初始化 → `tx_thread_sleep(20)` → 创建 `AppTaskKey`(4) / `AppTaskEE`(5)，
之后每 2s 打印心跳 `[HB] up=.. key=.. led=.. ee=..`。
`AppTaskEE()`：上电执行一次 `I2C_Test()`（单页 0x0000 / 跨页 0x003C / 高地址 0x2000，动态数据校验）
+ `EE_BootCounter_Test()`（0x0100 魔数 "BOOT"、0x0104 开机计数自增并读回校验）；收到串口 `e` 再跑一次 `I2C_Test()`。
`AppTaskKey()`：10ms 轮询按键（PA0 高电平有效，消抖后翻转 PA2 LED）并轮询串口命令：
`e` 重跑 EEPROM 测试 / `l` 翻转 LED / `s` 打印状态 / `h`(或 `?`) 帮助。

任务栈：三个任务各 2048B（GCC newlib-nano 的 printf 栈占用大于 Keil MicroLIB，公司工程为 1024/1024/2048）。
资源参考（Debug -O0）：FLASH 约 40KB / 256KB，主 RAM 约 14KB / 48KB。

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
