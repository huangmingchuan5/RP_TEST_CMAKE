# RP_TEST_CMAKE

`D:\PROJECTS_OF_COMPANY\DiagnosticBoard_V0.02_20250923` 的 CMake + GCC 版本。
原 Keil MDK(AC6) 工程未做任何修改。

## 基本信息

| 项目 | 内容 |
|---|---|
| MCU | STM32H743XIHx (Cortex-M7, 2MB Flash, 1MB RAM) |
| RTOS / 组件 | ThreadX 6.4.0 / NetXDUO 6.4.0 / FileX 6.4.0 / Lua 5.4.6 / cJSON |
| HAL | STM32H7xx HAL 1.9.0 + CMSIS 5.7.0 |
| 工具链 | arm-none-eabi-gcc 15.3 + CMake + Ninja |

## 目录结构

```
RP_TEST_CMAKE/
├── CMakeLists.txt                 顶层构建入口（工程名自动取目录名）
├── CMakePresets.json              Debug / Release 预设
├── STM32H743XIHx_FLASH.ld         GCC 链接脚本（对应 Keil stm32-v7.sct）
├── startup_stm32h743xx.s          GCC 启动文件（CMSIS 模板，向量表 -> ThreadX 端口）
├── run.sh                         一键编译（./run.sh / ./run.sh flash）
├── flash / flash-reset            OpenOCD 烧录配置（stm32h7x.cfg）
├── cmake/
│   ├── gcc-arm-none-eabi.cmake    工具链文件（Cortex-M7 + fpv5-d16 硬浮点）
│   └── sources.cmake              源文件清单（由 Keil 工程自动生成，勿手改）
├── platform/                       GCC 适配层（非原工程代码）
│   ├── syscalls.c / sysmem.c      newlib-nano 系统调用桩（来自 RP_BASE_CMAKE）
│   ├── retarget.c                 printf -> __io_putchar -> fputc(USART)
│   ├── gcc_compat.h               Keil 关键字兼容（__packed 等）
│   └── stubs.c                    QueueCanRecv 占位定义（见下）
├── BSP/                           从 RP_BASE_CMAKE 迁移的板级业务代码（已适配 H7 HAL）
│   ├── BSP_KEY.c/.h               PA0 按键
│   ├── BSP_LED.c/.h               PA2 LED
│   └── bsp_ee.c/.h                空壳，待实现
├── User/                          原工程应用/驱动代码（保持原结构，CMake 自动按清单编译）
├── Libraries/                     CMSIS + STM32H7xx HAL
├── ThreadX/ NetXDUO/ Filex/       RTOS 及组件（端口使用 ports/cortex_m7/gnu）
├── Lua/ cJSON/
└── Doc/
```

## 构建

```bash
./run.sh          # 生成 build/RP_TEST_CMAKE.elf / .bin / .hex
./run.sh flash    # 编译并用 OpenOCD(DAPLink) 烧录
```

或手动：

```bash
cmake -G Ninja -B build -DCMAKE_TOOLCHAIN_FILE=cmake/gcc-arm-none-eabi.cmake -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

## 相对 Keil 工程的改动说明

1. **RTOS 端口由 AC6 换为 GNU**
   - `ThreadX/ports/cortex_m7/gnu/src/*.S`（同 Keil 的 10 个汇编源）
   - `ThreadX/ports/cortex_m7/gnu/example_build/tx_initialize_low_level.S`
     已改：`_vectors -> g_pfnVectors`、`SYSTEM_CLOCK=400MHz`、SysTick 1ms（与 Keil 一致）
   - 头文件路径改指向 `ThreadX|NetXDUO/ports/cortex_m7/gnu/inc`
   - FileX 端口原本就是 gnu，另补拷了 `Filex/ports/generic`（`fx_port.h` 相对包含需要）
2. **启动文件** 换成 CMSIS 的 GCC 版；向量表里 PendSV/SysTick 由 ThreadX 端口强符号接管。
3. **链接脚本** 按 `stm32-v7.sct` 对应：
   - FLASH 2MB @0x08000000；.data/.bss/栈 @RAM_D1(0x24000000, 512K，等同 Keil RW_IRAM2)
   - `.RAM3` 固定在 SRAM3 0x30040000（32K）：NetX 以太网 DMA 描述符 `DMARxDscrTab/DMATxDscrTab/nx_driver_information`
   - 另预留 `.RAM_D2 / .RAM_D3` 段
4. **`User/main.c`** 3 处 `nx_icmp_ping(..., NULL, NULL, &response_ptr, 1000)`：
   第 4 参 `data_size` 应为 `ULONG`，GCC 14+ 把 `void* -> ULONG` 隐式转换当错误，改为 `0`（语义不变）。
5. **`platform/stubs.c`**：原 Keil 链接时 `gd_bsp_can.o` 因未被调用被死代码消除，未暴露
   `QueueCanRecv` 未定义；GCC 下中断向量保留了 FDCAN 中断函数导致链接失败。此处给
   `QueueCanRecv` 一个占位 `TX_QUEUE`。**启用 CAN 前请在 main.c 中创建真实队列并删除该占位。**
6. **`platform/retarget.c`**：Keil(microlib) 下 printf 走 `fputc`；GCC(newlib-nano) 走
   `_write -> __io_putchar`，故补 `__io_putchar`（与 fputc 相同：`HAL_UART_Transmit(&usart1handle, ...)`）。
7. **迁移自 RP_BASE_CMAKE 的 `BSP/`**：仅把 `stm32l4xx_hal.h/main.h` 换成 `stm32h7xx_hal.h`，
   逻辑原样保留。**注意引脚仍是 L431 板的 PA0(KEY)/PA2(LED)，H7 板请核对实际原理图后修改。**
   当前 `main.c` 尚未调用 `LED_GPIO_Config()`/`Key_GPIO_Config()`。

## 重新生成源文件清单

Keil 工程增删文件后：

```bash
python tools/gen_sources.py "D:/PROJECTS_OF_COMPANY/DiagnosticBoard_V0.02_20250923/Project/MDK-ARM(AC6)/project.uvprojx"
```
