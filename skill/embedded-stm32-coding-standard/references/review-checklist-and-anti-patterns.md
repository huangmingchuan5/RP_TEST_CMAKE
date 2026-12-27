# 代码审查清单与工作区真实反模式对照

本清单既用于新代码的 PR/提交自查，也记录了在本工作区现有工程中真实核实到的隐患与漂移点，方便后续重构时逐一清理。

---

## 1. 提交前快速审查清单

### A. 架构与构建
- [ ] 文件放在正确的层级（`core`/`bsp`/`dev`/`threadx`/`netxduo`/`app`），没有反向依赖。
- [ ] 公开函数已声明在对应 `.h`，没有新增空壳头文件或跨文件手写 `extern`。
- [ ] 宏配置只在单一事实源定义（`tx_user.h` / `nx_user.h` / `netx_app_config`），无重复定义警告。
- [ ] ThreadX 仍为 `OBJECT` 库，`startup_stm32*.s` 直接挂在可执行目标上。
- [ ] `POST_BUILD` 使用 `$<TARGET_FILE_NAME:...>`，兼容中文/特殊字符路径。
- [ ] OpenOCD 配置中 `adapter speed` 位于 `source target/...` 之后。

### B. 内存、MPU 与 Cache
- [ ] 所有 DMA 缓冲区/描述符不在 DTCM（`0x20000000`）；BDMA 缓冲区在 D3 SRAM（`0x38000000`）。
- [ ] 自定义段（`.dma_buffer` / `.RxDescripSection` / `.TxDescripSection` / `.NetXPoolSection`）均已在 `.ld` 中显式声明，并在编译后 `.map` 文件中核实地址、大小与对齐。
- [ ] MPU Region 覆盖了完整缓冲区长度，且所有 Region 在同一次 `Disable` / `Enable` 之间批量配置。
- [ ] 若使用 Cacheable DMA 缓冲区，起始地址与长度均为 32 字节对齐/整数倍，且收发前后正确 `Invalidate` / `Clean`。
- [ ] 跨编译器代码未裸用 Keil AC5 专有的 `__attribute__((at(...)))`。

### C. 格式、宏与防御性编程
- [ ] 符合 `.clang-format`：4 空格无 Tab、80 列宽、仅函数 `{` 换行、`PointerAlignment: Right`。
- [ ] 头文件保护宏无 `__` 双下划线前缀，未残留旧工程前缀（如 `STM32F4_...`）。
- [ ] 多语句宏用 `do { ... } while (0)` 包裹，所有参数/整体加括号。
- [ ] 字符串格式化使用 `snprintf`/`vsnprintf` 并夹紧 `vsnprintf` 返回值。
- [ ] 结构体持久化/跨端传输有定长类型、显式 `_rsv`、`magic`/`version`/`crc32` 与 `_Static_assert`。
- [ ] 所有关键 `HAL_*`、`tx_*`、`nx_*` 返回值均已检查或带理由 `(void)`。
- [ ] 多步申请失败有单出口 `goto cleanup` 释放资源，无泄漏。

### D. 实时、并发与网络
- [ ] `tx_initialize_low_level.S` 的 `SYSTEM_CLOCK` 与 `SystemClock_Config()` 主频一致。
- [ ] `HAL_SuspendTick()` 后执行的阻塞函数不依赖 `uwTick` 超时。
- [ ] 线程栈为 `static uint64_t`（8 字节对齐），非局部变量。
- [ ] 共享变量有 `volatile` 且读写两侧均使用 `TX_INTERRUPT_SAVE_AREA` + `TX_DISABLE`/`TX_RESTORE` 保护。
- [ ] 栈溢出回调及 ISR 不加锁、不休眠、不跑重栈格式化。
- [ ] `nx_tcp_socket_send()` / `nx_udp_socket_send()` 成功后**未**释放包，失败后**已**释放包。
- [ ] 多线程等待状态事件使用电平语义（`TX_AND` 不清零）而非破坏性脉冲清除。
- [ ] 文档、`README.md`、注释中的默认参数/硬件型号/日志通道与代码完全一致。

---

## 2. 本工作区真实发现的反模式与改进建议

| # | 文件 / 位置 | 观察到的问题 | 正确做法 |
|---|---|---|---|
| 1 | `STM32H743-ThreadX-NetXDuo_Demo/STM32H743XX_FLASH.ld` + `build/*.map` | 漏写了 `.RxDescripSection`、`.TxDescripSection`、`.NetXPoolSection`，链接器将其作为 orphan 段放到 AXI SRAM（`0x24000280` 等），而非 D2 SRAM（`0x30000000`） | 在 `.ld` 中显式放入 `RAM_D2` 的 `(NOLOAD)` 段，并用 `.map` 与 `ASSERT` 校验 |
| 2 | `STM32H7_ThreadX_NetxDuo/NetXDuo/App/app_netxduo.c`（L391–394） | `nx_udp_socket_send()` 后无条件调用 `nx_packet_release()`（Double Free）且未检查 send 返回值 | 仅在 `send != NX_SUCCESS` 时释放包 |
| 3 | `STM32H743-ThreadX-NetXDuo_Demo/User/app/src/threadx_kernel.c` | `OSStatInit()` / `AppTaskStat()` 中读写 `OSIdleCtr` 的关中断保护被注释掉，存在数据竞争 | 恢复并使用 `TX_INTERRUPT_SAVE_AREA` + `TX_DISABLE`/`TX_RESTORE` |
| 4 | `STM32H743-ThreadX-NetXDuo_Demo/User/app/src/threadx_kernel.c` | `my_stack_error_handler()` 在栈溢出回调中调用带互斥锁与 `vsnprintf` 的 `threadx_printf()` | 改用无锁、极简栈的直写寄存器输出或写入故障槽后复位 |
| 5 | `STM32H743-ThreadX-NetXDuo_Demo/User/app/src/app_eth_link_check.c` | `link_check_rx_refill()` 使用裸 `__disable_irq()` / `__enable_irq()` | 改用 `TX_INTERRUPT_SAVE_AREA` + `TX_DISABLE`/`TX_RESTORE`，防止嵌套时错误开中断 |
| 6 | `1-书籍配套例程-H743XI-V_20240311 (2)/30-ADC电压采集/.../bsp_adc.c` | 对 2 字节 `uint16_t` 调用 `SCB_InvalidateDCache_by_Addr(..., 2)`，且使用 Keil AC5 专有 `__attribute__((at(...)))` | 32 字节对齐并填充至 32 字节整数倍，或放入 Non-cacheable 段，并使用可移植条件宏 |
| 7 | `1-书籍配套例程-H743XI-V_20240311 (2)/12-GPIO输出.../User/led/bsp_led.h` | 多语句宏 `LED_RED` 等未用 `do { ... } while (0)` 包裹，且 `LED2_OFF` 后漏了分号 | 用 `do { LED1_ON; LED2_OFF; LED3_OFF; } while (0)` |
| 8 | `STM32H743-ThreadX-NetXDuo_Demo/User/app/inc/app_eth.h` 等 | 头文件为空壳，调用方在 `.c` 里手写 `extern` | 在模块 `.h` 直接声明公开 API |
| 9 | `STM32H743-ThreadX-NetXDuo_Demo/User/app/src/app_eth.c`、`app_tcp_server_echo.c` | 多处 `tx_thread_create()` / `tx_queue_create()` / `nx_*_enable()` 未检查返回值 | 统一检查返回状态，失败时打印错误或停在可诊断状态 |
| 10 | 多处文档/注释漂移 | `Demo/README.md` 仍写 SEGGER RTT 而代码已切 USART1；`bsp_eth.c` 注释写 `LAN8720A` 而 README/头文件写 `LAN8742A`；`app_eth_config.h` 注释写默认 DHCP 启用/`192.168.2.233` 而 `.c` 实为 `dhcp_enable = 0`/`192.168.31.31`；`.ld` 注释写 AXI SRAM 为 Write-back 而 `bsp.c` 实配 64KB Non-cacheable | 代码变更时同步更新头文件注释、`.ld` 注释与 `README.md` |
| 11 | `STM32H743-ThreadX-NetXDuo_Demo/User/app/inc/*.h` | 保护宏混用旧模板前缀 `STM32F4_TX_NETX_TEMPLATE_*` 与双下划线 `__BSP_H` | 统一为无双下划线的 `<LAYER>_<MODULE>_H` |
| 12 | `STM32H743-ThreadX-NetXDuo_Demo/User/app/src/app_tcp_server_echo.c` | `tcp_server_echo_setup_entry()` 初始化完成后死循环 `tx_thread_sleep(10000)` 长期占着线程栈与 TCB | 若无后续工作，可由调度/管理线程按 `TX_TERMINATED` 回收或复用到已有维护线程 |
| 13 | `STM32H7_ThreadX_NetxDuo/NetXDuo/App/app_netxduo.c` | 含 `#if 0` 大块废弃测试代码；`bind` 失败直接 `return` 未 `delete` socket | 删除无用 `#if 0`（历史交给 git），失败路径走 `goto cleanup` |
| 14 | `02_V7板例程/V7-3002.../User/main.c` | 全部 Tab 缩进混排、注释文件名误写为 `mian.c` | 用 `.clang-format` 统一为 4 空格，提交前复核文件头注释 |

---

## 3. 正例标杆（推荐参考）

- **配置结构与边界锁定**：`User/app/inc/app_eth_config.h`（定长字段 + `_rsv` + `_Static_assert` + Public/Internal API 分层）。
- **无依赖 `uwTick` 的早启串口轮询**：`User/bsp/src/bsp_uart.c`（带 `guard` 计数上界，杜绝 `HAL_SuspendTick()` 后死锁）。
- **多终端串行日志**：`User/app/src/threadx_printf.c`（`TX_INHERIT` 互斥锁 + 行缓冲 + 固定 7 字符标签 + `vsnprintf` 夹紧）。
- **电平语义状态订阅**：`User/app/src/app_eth_link_check.c`（`TX_AND` 非清除语义 + 每线程 `struct link_sub`）。
- **单出口资源清理与包所有权**：`User/app/src/app_tcp_client_echo.c`（`goto delete_socket` + 仅失败时 `nx_packet_release`）。
- **CMake `OBJECT` 库与中文路径兼容**：`CMakeLists.txt` + `cmake/threadx.cmake`（`$<TARGET_FILE_NAME:...>` + `INTERFACE` 单一配置源）。
