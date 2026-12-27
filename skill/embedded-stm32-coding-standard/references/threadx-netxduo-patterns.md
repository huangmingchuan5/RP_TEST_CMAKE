# ThreadX 与 NetX Duo 并发与网络编程模式

本文提炼自 `STM32H743-ThreadX-NetXDuo_Demo`、`STM32H7_ThreadX_NetxDuo` 及安富莱 V7 ThreadX 教程例程，固化 RTOS 线程、同步原语与 TCP/IP 协议栈的标准写法。

---

## 1. ThreadX 内核启动与任务生命周期

### 1.1 标准启动时序

```text
main()
  ├─ System_Init()        // MPU -> I/D-Cache -> HAL_Init -> SystemClock_Config -> UART_Init
  ├─ HAL_SuspendTick()    // 冻结 HAL TIM7 tick，防止内核启动前触发依赖 OS 的逻辑
  └─ tx_kernel_enter()    // 强符号 PendSV/SysTick 接管调度（永不返回）
        └─ tx_application_define()
              ├─ AppTaskStart (prio 2)
              ├─ AppTaskStat  (prio 30, 可选)
              └─ AppTaskIDLE  (prio 31, 可选)
                    └─ AppTaskStart 运行：
                          ├─ OSStatInit()（若启用空闲计数统计）
                          ├─ HAL_ResumeTick()
                          ├─ threadx_printf_mutex_init()
                          ├─ tx_thread_stack_error_notify(stack_error_cb)
                          ├─ bsp_Init()（允许 tx_thread_sleep）
                          ├─ AppTaskCreate()（集中创建各业务模块 *_create()）
                          └─ 启动任务自终止或进入 1ms 周期维护循环
```

> **提示**：若使用 `TX_ENABLE_EXECUTION_CHANGE_NOTIFY`（如 `V7-3018` 低功耗例程），可直接基于 `_tx_execution_*` 时间统计 CPU 利用率，更精确且无需维护 `OSIdleCtr` 竞争计数器。若保留 `OSTaskStart` 自终止，请在 `AppTaskStat` 删除它之前确认 `tx_thread_state == TX_TERMINATED`（不要长期保留只 `sleep(10000)` 的僵尸 `setup` 线程）。

### 1.2 任务栈与控制块

- 栈必须具有静态或全局生命周期，并保证 **8 字节对齐**（Cortex-M AAPCS 要求）：
  ```c
  #define APP_FOO_THREAD_PRIO       10U
  #define APP_FOO_THREAD_STACK_SIZE 2048U

  static TX_THREAD s_foo_tcb;
  static uint64_t s_foo_stack[APP_FOO_THREAD_STACK_SIZE / sizeof(uint64_t)];
  ```
- `tx_thread_create()` 必须检查返回值：
  ```c
  status = tx_thread_create(&s_foo_tcb, "App Foo", foo_entry, 0U,
                            s_foo_stack, sizeof(s_foo_stack),
                            APP_FOO_THREAD_PRIO, APP_FOO_THREAD_PRIO,
                            TX_NO_TIME_SLICE, TX_AUTO_START);
  if (status != TX_SUCCESS) {
      /* 记录错误或进入可诊断故障处理 */
  }
  ```

### 1.3 栈溢出检测规范

- 仅在 `User/threadx/tx_user.h` 中启用 `#define TX_ENABLE_STACK_CHECKING`（自动保留 `0xEF` 填充）。
- `my_stack_error_handler(TX_THREAD *thread_ptr)` 执行时系统已处于异常栈风险状态：
  - **禁止**获取互斥锁（如带锁 `threadx_printf`），**禁止**调用 `vsnprintf` 等大栈消耗函数。
  - **推荐**：直接关中断后用极简零锁寄存器输出函数打印 `thread_ptr->tx_thread_name`、栈大小与指针，或写入备份寄存器/RAM 故障记录区后触发看门狗/软复位。

---

## 2. 优先级规划表（数值越小优先级越高）

在 `tx_user.h` / `nx_user.h` 与业务头文件里统一登记，防止隐式优先级倒置：

| 优先级 | 线程 / 组件 | 说明 |
|---|---|---|
| `0` | ThreadX System Timer Thread | 内核默认（若未设 `TX_TIMER_PROCESS_IN_ISR`） |
| `2` | `NetX IP Instance` / `AppTaskStart` | IP 线程处理延迟收包与协议栈定时，必须高于网络业务线程 |
| `3–5` | 实时网络应用线程（如 Echo server/client） | 避免被后台监控线程饿死 |
| `6` | NetX DHCP 内部线程（`NX_DHCP_THREAD_PRIORITY`） | 高于后台管理，低于实时业务 |
| `10` | 以太网后台线程（`App ETH` 状态表 / `link_check` / `dhcp` 控制） | 周期轮询与状态机切换 |
| `11–29` | 普通业务线程 | 按实时性依次排布 |
| `30` | `AppTaskStat` | 统计与周期日志 |
| `31` | `AppTaskIDLE` | 空闲计数 / 低功耗 `WFI` |

---

## 3. 同步原语与临界区规范

### 3.1 临界区保护

- **短小临界区（如计数器清零/快照、描述符 `BackupAddr0`/`DESC0` 成对写入）**：统一使用 ThreadX 提供的状态保存/恢复宏，**不要**裸写 `__disable_irq()` / `__enable_irq()`（若外层已关中断，裸 `__enable_irq()` 会错误提前开中断！）：
  ```c
  TX_INTERRUPT_SAVE_AREA

  TX_DISABLE
  snapshot = s_idle_ctr;
  s_idle_ctr = 0UL;
  TX_RESTORE
  ```
- 若采用 `BASEPRI` 方案（参考 `V7-3006`），确保高实时零延迟中断优先级高于 `BASEPRI` 阈值，且这些中断**绝对禁止**调用任何 `tx_*` API。

### 3.2 互斥锁与锁顺序

- 多优先级线程共用资源（如串口日志 `AppPrintfSemp`）**必须**使用 `TX_INHERIT` 开启优先级继承，防止优先级翻转。
- 涉及多把锁时（例如 TCP Server 的 `s_listen_mutex` 与 NetX 内部的 `ip.nx_ip_protection`），在模块注释顶部写明**全局固定加锁顺序**，禁止任何反向加锁路径。
- **禁止**在持锁期间阻塞等待网络 I/O、用户事件或调用 `tx_thread_sleep()`。

### 3.3 状态广播使用「电平语义」事件标志

多个线程同时等待状态（如 `link UP` / `link DOWN`）时，不要使用 `TX_OR_CLEAR`（会被先唤醒的线程吃掉事件）。推荐采用 `app_eth_link_check.c` 的纯电平语义：

- 维护互斥的两个 bit：`EVT_LINK_UP` 与 `EVT_LINK_DOWN`；状态切换时先清对侧 bit 再置本侧 bit。
- 等待端统一使用 `TX_AND`（**不带 `CLEAR`**），所有订阅者互不抢事件、不会丢事件。
- "等待状态变化"通过每线程自带 `struct link_sub { last_state; }` 等待对立电平 bit 实现。

---

## 4. NetX Duo 核心编程模式

### 4.1 包（`NX_PACKET`）所有权铁律

> **所有权唯一转移规则**（无论 TCP 还是 UDP）：
> - `nx_tcp_socket_send()` / `nx_udp_socket_send()` 返回 **`NX_SUCCESS`**：包所有权已移交 NetX Duo，调用方**严禁**再调用 `nx_packet_release()`（否则 Double Free 破坏包池链表）。
> - 返回 **非 `NX_SUCCESS`**：包所有权仍在调用方，**必须**调用 `nx_packet_release()`（否则泄漏直至包池枯竭）。
> - `nx_tcp_socket_receive()` / `nx_udp_socket_receive()` / `nx_icmp_ping()` 返回 `NX_SUCCESS` 后获得的包，在消费完且未移交给 `send` 的情况下必须释放。

**反例**（来自 `STM32H7_ThreadX_NetxDuo/NetXDuo/App/app_netxduo.c`）：
```c
nx_udp_socket_send(&UDPSocket, dataPacket, sourceIp, sourcePort);
nx_packet_release(dataPacket);  /* BUG: 发送成功后 double-free! */
```

**正例**（来自 `STM32H743-ThreadX-NetXDuo_Demo/User/app/src/app_tcp_client_echo.c`）：
```c
status = nx_tcp_socket_send(socket_ptr, packet_ptr, timeout);
if (status != NX_SUCCESS) {
    nx_packet_release(packet_ptr);
    return status;
}
```

### 4.2 常见状态码显式处理

| 状态码 | 含义 | 推荐处理 |
|---|---|---|
| `NX_NO_PACKET` (`0x01`) | 接收超时无数据 | 正常继续循环（检查 link 状态或退避） |
| `NX_NOT_BOUND` (`0x24`) | 未绑定 / DHCP 等待超时 | 执行回退或重新绑定 |
| `NX_NOT_CONNECTED` (`0x38`) | 对端已 RST 退出 ESTABLISHED | disconnect 清理时按预期路径忽略并继续 `unaccept` |
| `NX_DISCONNECT_FAILED` (`0x41`) | disconnect 等待中被 RST 异步唤醒 | disconnect 清理时按预期路径忽略并继续 `unaccept` |
| `NX_CONNECTION_PENDING` (`0x48`) | `relisten` 时队列里已有排队 SYN | 循环消化下一个槽位（务必加重入保护！） |

### 4.3 多客户端 TCP Server 动态 `unlisten`/`listen` 模型

当 Socket 数量固定且有限时（参考 `app_tcp_server_echo.c`）：

1. 维持核心不变式：`s_listen_active == NX_TRUE` ⟺ 当前端口已注册 `listen_request`。
2. `free_q` 为空时主动 `nx_tcp_server_socket_unlisten()`，让超额 SYN 直接收 RST 快速失败，而非在 `listen_queue` 里挂死。
3. `relisten` 返回 `NX_CONNECTION_PENDING` 时会**同步重入** listen callback，必须使用 `s_refill_in_progress` 标志防重入，由外层 `while` 循环继续排空 `listen_queue` 或 `free_q`。
4. worker 归还 socket 时：若 `!s_listen_active` 则 `listen` 重开门，否则推回 `free_q`。
5. 不依赖 `ip.nx_ip_driver_link_up` 判断物理链路是否已 enable——由应用层显式维护 `driver_enabled` 标志（因为 NetX IP 线程在调驱动之前就预设了该字段且失败不回滚）。

### 4.4 配置中心与异步 `apply` 模式

参考 `app_eth_config.{h,c}`：

- 维护三份状态：`s_current`（运行中）、`s_pending`（待应用暂存）、`s_status`（对外只读运行时状态），统一用 mutex 串行化。
- `app_eth_config_apply(cfg)` 只做校验（`magic`/`version`/掩码连续性/网关同子网）+ 写入 `s_pending` + 发事件标志，立即返回；实际断连/DHCP 重启在控制线程执行，避免阻塞调用方。
- 无法热切换的参数（如 MAC 地址）在变更时明确注释并执行受控软复位。

### 4.5 包池与 RX 描述符防死锁

- `nx_user.h` 启用 `NX_DHCP_CLIENT_USER_CREATE_PACKET_POOL` 显式复用受控包池。
- 周期性在状态表中打印包池指标：`total`、`free`、`empty_req`、`suspended`、`invalid`；压测时关注 `empty_req` 是否持续上涨。
- Link UP 时定期检测并补齐因包池暂时耗尽而留空的 RX DMA 描述符（参考 `link_check_rx_refill()`，需持 `ip.nx_ip_protection` 互斥锁并用 `TX_INTERRUPT_SAVE_AREA` 保护描述符双寄存器更新）。
