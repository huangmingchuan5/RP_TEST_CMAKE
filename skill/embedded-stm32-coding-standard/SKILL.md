---
name: embedded-stm32-coding-standard
description: >-
  Standard coding, architecture, concurrency, memory/cache, and review guidelines
  for STM32H7/F4 embedded C projects using HAL, ThreadX, NetX Duo, and CMake/GCC.
  Use this skill whenever the user asks to write, refactor, port, debug, or
  review embedded firmware code, BSP drivers, RTOS threads, NetX Duo networking
  modules, linker scripts, MPU/Cache configs, or CMake build files in this workspace.
---

# STM32 嵌入式代码编写标准（HAL + ThreadX + NetX Duo + CMake）

本规范提炼自本工作区内的核心工程与参考例程（以 `STM32H743-ThreadX-NetXDuo_Demo` 为现代工程基线，融合 `STM32H7_ThreadX_NetxDuo`、安富莱 V7/V6 ThreadX 例程及野火 H743XI HAL 例程的工程实践与踩坑经验）。

---

## 1. 适用范围与参考文档导航

按需读取下列参考文件以获取深度细节，避免上下文膨胀：

| 任务场景 | 参考文档 |
|---|---|
| 配置链接脚本 `.ld`、DMA 缓冲区、MPU Region、I/D-Cache 一致性、跨编译器段属性 | [stm32h7-memory-mpu-cache.md](./references/stm32h7-memory-mpu-cache.md) |
| 编写 ThreadX 任务、锁/事件标志、栈检查、NetX Duo Socket/包池/DHCP/动态 listen | [threadx-netxduo-patterns.md](./references/threadx-netxduo-patterns.md) |
| 提交前自查、Code Review、识别本项目历史代码中的真实反模式 | [review-checklist-and-anti-patterns.md](./references/review-checklist-and-anti-patterns.md) |
| 新建规范模块时的起步骨架（严格符合 `.clang-format`） | [module_template.h](./resources/module_template.h)、[module_template.c](./resources/module_template.c) |

---

## 2. 分层架构与目录规范

现代 CMake 工程采用清晰的单向依赖分层，禁止跨层随意 `#include` 或把驱动逻辑写进 `main.c`：

```text
User/
├─ main.c                 # 极简入口：System_Init() -> HAL_SuspendTick() -> tx_kernel_enter()
├─ core/                  # MCU 启动与系统支撑：system / hal_msp / it / timebase_tim / syscalls / sysmem
├─ bsp/{inc,src}/         # 板级支持包：System_Init / bsp_Init / 时钟 / MPU / 串口 / 以太网硬件
├─ dev/<chip>/            # 独立外设芯片驱动（如 lan8742/），与 MCU 无强耦合
├─ threadx/               # tx_user.h + tx_initialize_low_level.S
├─ netxduo/               # nx_user.h + STM32 ETH 驱动 + PHY 适配层
└─ app/{inc,src}/         # ThreadX 内核引导、任务管理、日志输出与业务线程
cmake/                    # 分层 OBJECT 库脚本（threadx / netxduo / stm32h7 / bsp / toolchain）
```

### 强制架构约束

1. **双阶段初始化分离**：
   - `System_Init()`（OS 启动前调用一次）：`MPU_Config()` → `SCB_EnableICache()/DCache()` → `HAL_Init()` → `SystemClock_Config()` → 早期调试通道（`UART_Init()`）。此阶段**禁止**调用 `tx_*` 服务。
   - `bsp_Init()`（ThreadX 启动任务 `AppTaskStart` 中、`HAL_ResumeTick()` 之后调用）：允许使用 `tx_thread_sleep()` 的外设初始化（如 PHY 复位等待、I2C/SPI 器件初始化）。
2. **禁止空壳头文件与手写 `extern`**：模块的公开函数必须在对应 `.h` 中声明；禁止像历史遗留文件那样留空头文件再在调用处手写 `extern void foo(void);`。
3. **Public API 与 Internal API 分离**：确需跨模块但仅限特定协作者调用的函数，使用下划线前缀（如 `_app_eth_status_set()`），并在头文件 `@par Internal API` 段落显式标注允许的调用方。
4. **单一事实源（Single Source of Truth）**：
   - 编译宏与头文件路径统一收敛到顶层 `INTERFACE` 目标（如 `netx_app_config`）。
   - ThreadX / NetX Duo 配置宏只在 `tx_user.h` / `nx_user.h` 中定义，**禁止**在 CMake `target_compile_definitions` 重复定义（如 `TX_ENABLE_STACK_CHECKING`），防止 `redefined` 警告。
   - MAC/IP 等运行参数由配置中心模块持有，驱动层初始化时从中读取快照，避免多处硬编码。
5. **构建系统规则（CMake + Ninja + GCC）**：
   - 交叉编译启用 `-std=gnu11`（`CMAKE_C_STANDARD 11`），`-mcpu=cortex-m7 -mfpu=fpv5-d16 -mfloat-abi=hard`，`-fdata-sections -ffunction-sections` 与 `-Wl,--gc-sections`。
   - **ThreadX 必须用 `OBJECT` 库**（禁止改为静态库 `.a`）：否则强符号 `PendSV_Handler` / `SysTick_Handler` 无法覆盖启动文件的 `.weak` 空实现，导致调度心跳静默丢失。
   - `startup_stm32*.s` 必须直接加入 `add_executable()` 源码列表，保证 `.isr_vector` 段不会被丢弃。
   - Windows 含中文/全角括号路径下，`POST_BUILD` 调用 `objcopy` / `size` 必须使用 `$<TARGET_FILE_NAME:...>` 而非绝对路径。
   - `CMAKE_EXPORT_COMPILE_COMMANDS ON` 配合 `.clangd` 提供精准索引。
   - OpenOCD 脚本中 `adapter speed` 必须写在 `source [find target/stm32h7x.cfg]` **之后**，防止被目标脚本默认值静默覆盖。

---

## 3. 代码格式与注释规范

严格对齐项目根目录 `.clang-format`（Linux kernel 风格改造为 4 空格）：

- **编码与换行**：UTF-8（无 BOM），统一换行符（新文件使用 LF；修改既有文件保持其原换行符，避免无意义 diff）。
- **缩进与行宽**：`IndentWidth: 4`，`UseTab: Never`（全工程禁止 Tab 缩进），`ColumnLimit: 80`，`MaxEmptyLinesToKeep: 1`。
- **大括号**：仅函数定义左大括号换行（`AfterFunction: true`）；`if` / `else` / `for` / `while` / `switch` / `struct` / `enum` / `union` 左大括号同行，禁止单行折叠块/循环/短函数。
- **空格与指针**：`PointerAlignment: Right`（`uint8_t *buf`）；`SpaceBeforeParens: ControlStatements`；`SpaceAfterCStyleCast: false`；`#include` 保持分组顺序（`SortIncludes: false`）。
- **文件头与 Doxygen 注释**：
  - 每个 `.h` / `.c` 头部提供 `@file`、`@brief`，必要时补充 `@note`、`@par Public API`、`@par Internal API`。
  - 对外函数及复杂内部函数使用 Doxygen 注释写明 `@param`、`@return` 与前置条件/所有权契约（例如 "send 成功后包归 NetX，失败由调用方 release"）。
  - 行内注释解释 **"为什么（约束/硬件行为/并发不变式）"**，不要复述代码表面动作。
  - **注释必须随代码同步维护**（含 `README.md`、默认 IP/DHCP 开关、PHY 型号、日志通道）。
- **头文件保护宏**：使用全局唯一且不以下划线开头的宏名，推荐 `<MODULE>_H` 或 `<LAYER>_<MODULE>_H`（如 `BSP_UART_H`、`APP_ETH_CONFIG_H`）；禁止在新建文件中使用 `__XXX_H` 双下划线保留标识符，或遗留旧工程模板前缀（如 `STM32F4_...`）。

---

## 4. 命名、类型、宏与防御性编程

### 4.1 命名约定

| 对象 | 规则 | 示例 |
|---|---|---|
| 文件名 | 全小写蛇形，体现层级 | `bsp_uart.c`、`app_eth_config.h`、`threadx_printf.c` |
| 公开函数 | `<module>_<action>` | `bsp_uart_write()`、`app_eth_config_apply()` |
| 内部跨模块函数 | `_<module>_<action>`（注明调用方限制） | `_app_eth_status_set()` |
| 模块私有函数/变量 | 强制 `static`；状态变量推荐 `s_` 前缀 | `static TX_MUTEX s_lock;`、`static uint8_t s_inited;` |
| 宏 / 常量 / 枚举项 | 全大写蛇形 + 模块前缀 + 无符号后缀 | `APP_ETH_CONFIG_MAGIC`、`30000UL`、`115200U` |
| 硬件表驱动配置 | `static const` 结构体数组 | `static const struct gpio_pin_cfg s_keys[]` |

### 4.2 类型与结构体布局

1. 硬件寄存器、协议报文、持久化结构一律使用 `<stdint.h>` 定长类型（`uint8_t`/`uint16_t`/`uint32_t`/`int32_t`），数组长度和内存偏移使用 `size_t`。
2. 中断与主循环/线程共享的标志、计数及 MMIO 寄存器必须加 `volatile`（或 `__IO`），禁止只靠普通变量轮询。
3. 持久化/跨平台协议结构体：显式保留 `_rsv*` 填充字段、包含 `magic`/`version`/末尾 `crc32`、注释注明字节序（如 NetX `IP_ADDRESS()` 为**主机序** `uint32_t`），并用 **`_Static_assert(sizeof(...) == N, "...")`** 锁定尺寸。

### 4.3 宏安全规则

- 多语句宏**必须**使用 `do { ... } while (0)` 包裹，每条语句带分号（防止类似旧例程 `LED_RED` 漏分号导致 `if (...) LED_RED;` 语法破坏）。
- 函数式宏的每个参数及整体表达式必须加括号。
- 若参数可能含副作用，优先使用 `static inline` 函数而非宏。

### 4.4 边界检查、字符串与错误处理

- 字符串格式化一律使用 `snprintf` / `vsnprintf`；调用 `vsnprintf` 后**必须夹紧返回值**（返回值是"若无截断应写入的长度"）：
  ```c
  n = vsnprintf(buf, sizeof(buf), fmt, args);
  if (n <= 0) {
      return;
  }
  if (n > (int)sizeof(buf) - 1) {
      n = (int)sizeof(buf) - 1;
  }
  ```
- 对外函数入口检查指针 `NULL`（或 `NX_NULL`）、长度 `0` 及模块初始化标志 `s_inited`。
- **禁止静默丢弃关键返回值**：`HAL_*`、`tx_*`、`nx_*` 的初始化、创建、分配、发送函数必须检查返回值并记录错误或走回退路径；确实有意忽略时显式强转 `(void)` 并写明理由。
- 多步初始化/资源申请失败时使用单出口 `goto cleanup` / `goto fallback` 顺序释放已申请资源（参考 `tcp_client_echo_connect()`）。

---

## 5. STM32H7 硬件与 HAL 关键规则

1. **时基严格分离**：ThreadX 独占 `SysTick`（1 kHz）和 `PendSV`；HAL 时基改用独立硬件定时器（如 `TIM7`，见 `stm32h7xx_hal_timebase_tim.c`）。`tx_initialize_low_level.S` 中的 `SYSTEM_CLOCK` 宏**必须**与 `SystemClock_Config()` 的 `SYSCLK` 严格一致（480 MHz / 400 MHz 不可混用）。
2. **`HAL_SuspendTick()` 后的超时陷阱**：`main.c` 在进入内核前挂起 HAL tick 后，`uwTick` 会冻结。任何可能在此窗口内执行的函数（如早期串口日志 `bsp_uart_write()`）**禁止依赖 `HAL_Delay()` 或 `HAL_UART_Transmit()` 超时**，应使用有界的寄存器轮询计数器（`volatile uint32_t guard`）。
3. **480 MHz 时钟顺序（H743）**：`HAL_PWREx_ConfigSupply()` → 切换 `PWR_REGULATOR_VOLTAGE_SCALE0`（需 `SYSCFG` 时钟已在 `HAL_MspInit()` 中使能）→ 等待 `PWR_FLAG_VOSRDY` → 配置 PLL（核对 `PLLRGE`/`PLLVCOSEL` 与参考频率匹配）→ `HAL_RCC_ClockConfig(..., FLASH_LATENCY_4)`。使用高速 IO 时开启 `CSI` + `SYSCFG` + `HAL_EnableCompensationCell()`；使用 D2 SRAM 时确认 `__HAL_RCC_D2SRAMx_CLK_ENABLE()` 已开启。
4. **外设特殊约束**：核对芯片勘误与引脚特性（如 H743 `PC3_C` 模拟开关 `HAL_SYSCFG_AnalogSwitchConfig`）；修改外设驱动必须核对原理图上的 PHY 型号（LAN8742A vs LAN8720A）、复位方式（独立 GPIO vs 直连 MCU NRST）及 RMII 引脚复用。
5. **中断优先级**：使用 ThreadX `BASEPRI` 方案或 RTOS 管理的 ISR 时，中断优先级必须符合内核临界区阈值；系统异常 `SVC`/`PendSV` 设为最低优先级 `0xFF`，`SysTick` 设为较高但非最高（如 `0x40`），外设中断（如 `ETH_IRQn`）按业务实时性统一规划（如优先级 7）。
6. **跨编译器属性**：DMA 段放置优先使用 GCC `__attribute__((section(".dma_buffer"), aligned(32)))` 或 `#if defined(__ICCARM__) / __CC_ARM / __ARMCC_VERSION / __GNUC__` 分支封装；禁止在新建通用代码中直接使用 Keil AC5 专有的 `__attribute__((at(0x...)))`。

---

## 6. ThreadX 与 NetX Duo 核心规范

完整模式与状态机设计见 [threadx-netxduo-patterns.md](./references/threadx-netxduo-patterns.md)。速记红线：

- **任务栈**：静态数组按 8 字节对齐 `static uint64_t s_stk[STK_SIZE / sizeof(uint64_t)];`，严禁使用局部变量作为线程栈。
- **栈溢出检测**：在 `tx_user.h` 开启 `TX_ENABLE_STACK_CHECKING` 并注册 `tx_thread_stack_error_notify()`；**回调中禁止加互斥锁或运行 `vsnprintf` 等重栈操作**。
- **临界区与锁**：短小共享变量（如 `OSIdleCtr`）读写双方都必须使用 `TX_INTERRUPT_SAVE_AREA` + `TX_DISABLE`/`TX_RESTORE` 保护（禁止注释掉保护开关，也禁止在嵌套上下文盲目调用 `__enable_irq()`）；跨优先级共享互斥锁使用 `TX_INHERIT`；多锁场景在注释中写明固定加锁顺序。
- **事件语义**：多消费者状态等待（如链路 UP/DOWN）优先使用**电平语义** + `TX_AND`（不清零），避免 `TX_OR_CLEAR` 导致丢事件。
- **NetX Duo 包所有权**：`nx_tcp_socket_send()` / `nx_udp_socket_send()` **返回 `NX_SUCCESS` 后包归协议栈管理，严禁再次 `nx_packet_release()`；返回非 `NX_SUCCESS` 时调用方必须 `nx_packet_release()`**。
- **日志串行化**：业务日志统一经由带互斥锁与行缓冲的 `threadx_printf()`（固定宽度逻辑终端标签如 `[MGMT] `、`[ETH]  `、`[NETX] `、`[OTHER]`），按 `\n` 整行发出，避免多线程半行交错。
- **避免依赖内核内部符号**：非必要不直接访问 `_tx_timer_thread` 等私有符号；若使用执行时间统计 `_tx_execution_*`，必须受 `TX_ENABLE_EXECUTION_CHANGE_NOTIFY` 宏保护。

---

## 7. 标准开发与审查工作流

每次新建模块、修改驱动或审查嵌入式代码时，按以下步骤执行并逐项验证：

1. **定层与定接口**：确定文件归属（`core`/`bsp`/`dev`/`app`），先写清 `.h` 的公开契约、内部接口边界、并发上下文与资源所有权。
2. **核对硬件与内存约束**：参照 [stm32h7-memory-mpu-cache.md](./references/stm32h7-memory-mpu-cache.md) 确认缓冲区 RAM 域、MPU Region 覆盖范围、32 字节对齐以及引脚/时钟/中断优先级。
3. **实现代码**：基于 [module_template.h](./resources/module_template.h) 和 [module_template.c](./resources/module_template.c) 起步，遵守第 3–6 节规范。
4. **同步构建与文档**：更新 `CMakeLists.txt` 或对应 `cmake/*.cmake`（确认 `OBJECT` 库语义）、`*.ld`（若有新段）、`tx_user.h`/`nx_user.h`（单一事实源）及受影响的注释/README。
5. **编译与产物验证**：
   - 使用 `./run.sh` 或 `cmake --preset Debug && cmake --build build` 编译（Windows 下遇 mingw 高并行死锁则改用 `JOBS=2 ./run.sh`）；检查新增代码零 warning。
   - **必查 `.map` 文件**：核对 `.dma_buffer`、`.RxDescripSection`、`.TxDescripSection`、`.NetXPoolSection` 等自定义段是否落在预期的 D2/D3 SRAM 地址且尺寸非异常、无 orphan 段漂移进 Cache 区。
   - 若安装了 `clang-format`，执行格式校验确认符合 `.clang-format`。
   - 对照 [review-checklist-and-anti-patterns.md](./references/review-checklist-and-anti-patterns.md) 完成最终自查。
   - 有硬件连接时，通过串口/RTT 验证启动横幅、栈水位、包池余量（`free`/`empty_req`/`invalid`）及异常断连恢复路径。

---

## 8. 十大红线速查

1. **禁止**把 ThreadX 编成静态库 `.a`（会丢失 `PendSV_Handler` / `SysTick_Handler` 强符号覆盖）。
2. **禁止**把 DMA 缓冲区/描述符放到 DTCM（`0x20000000`），也**禁止**让自定义段因 `.ld` 漏写变成 orphan 段。
3. **禁止**对未按 32 字节对齐且未按 32 字节取整填充的变量调用 `SCB_InvalidateDCache_by_Addr()`。
4. **禁止**在 `HAL_SuspendTick()` 之后调用依赖 `uwTick` 超时的 `HAL_*` 阻塞函数。
5. **禁止**在 `nx_tcp_socket_send()` / `nx_udp_socket_send()` 成功后调用 `nx_packet_release()`，或失败后忘记释放。
6. **禁止**在栈溢出回调或 ISR 中获取互斥锁、休眠或执行重栈格式化。
7. **禁止**对跨线程/中断共享的计数器或标志省略 `volatile` 及临界区保护。
8. **禁止**在业务代码里留下不带 `do { ... } while (0)` 的多语句宏或漏检查 `tx_*`/`nx_*`/`HAL_*` 关键返回值。
9. **禁止**让 `tx_initialize_low_level.S` 的 `SYSTEM_CLOCK` 与 `SystemClock_Config()` 实际主频脱节。
10. **禁止**在文档与代码之间留存漂移（日志通道、PHY 型号、默认 DHCP/IP、MPU 策略必须与实码一致）。
