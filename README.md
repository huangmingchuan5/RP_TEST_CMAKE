# RP_TEST_CMAKE

基于 `RP_BASE_CMAKE`（STM32L431VCTx，已测通配置）整理的干净基础工程：
CMake + GCC + Ninja，HAL 驱动 + 已测通的按键/LED 最小业务，可直接开始写新代码。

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
