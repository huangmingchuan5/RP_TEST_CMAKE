# STM32H7 存储域、链接脚本、MPU 与 D-Cache 规范

本文针对 STM32H743/H750（Cortex-M7 双精度 FPU，32 字节 L1 D-Cache 行）整理本工作区的内存规划与一致性规范。

---

## 1. STM32H743 内部 RAM 域与访问矩阵

| RAM 域 | 起始地址 | 容量 | DMA 可访问性 | 推荐用途 |
|---|---|---|---|---|
| `ITCMRAM` | `0x00000000` | 64 KB | 仅 CPU（DMA 不可直接访问） | 极高频中断/算法热代码 |
| `DTCMRAM` | `0x20000000` | 128 KB | **DMA1/DMA2/ETH 均不可访问** | 热点变量、低延迟栈、非 DMA 数据 |
| `RAM` (AXI SRAM, D1) | `0x24000000` | 512 KB | DMA1/DMA2/MDMA/SDMMC 可访问 | 主 `.data`/`.bss`、ThreadX 任务栈与字节池（默认 Write-back Cacheable，或显式划分非 Cache 区） |
| `RAM_D2` (SRAM1/2/3) | `0x30000000` | 288 KB | DMA1/DMA2/ETH DMA 可访问 | 以太网 RX/TX 描述符、NetX 包池、ADC/UART/SPI DMA 缓冲区（使用前确保 `__HAL_RCC_D2SRAM1/2/3_CLK_ENABLE()`） |
| `RAM_D3` (SRAM4) | `0x38000000` | 64 KB | **BDMA 唯一可访问 SRAM** | D3 域低功耗外设与 BDMA 缓冲区（如 `ADC3`） |

> **关键规则**：BDMA 只能访问 D3 SRAM（`0x38000000`）；DMA1/DMA2/ETH DMA **绝不能**指向 DTCM（`0x20000000`），否则写入静默失效，CPU 读回恒为 0。

---

## 2. 链接脚本（`.ld`）强制约定

### 2.1 GNU ThreadX 必需符号

`User/threadx/tx_initialize_low_level.S` 依赖以下链接脚本符号（推荐在 `.ld` 中 `PROVIDE`，不要改动官方汇编以便升级内核）：

```ld
_estack = ORIGIN(RAM) + LENGTH(RAM);  /* 必须与 .data/.bss/heap 同处一块 RAM，否则 _sbrk 算错堆上限 */

.isr_vector :
{
  . = ALIGN(4);
  PROVIDE ( _vectors = . );
  KEEP(*(.isr_vector))
  . = ALIGN(4);
} >FLASH

PROVIDE ( __RAM_segment_used_end__ =
          ADDR(._user_heap_stack) + SIZEOF(._user_heap_stack) + 0x8000 );
ASSERT ( __RAM_segment_used_end__ < ORIGIN(RAM) + LENGTH(RAM) - _Min_Stack_Size,
         "AXI SRAM 剩余空间不足：请减小 _Min_Heap_Size 或 ThreadX 保留余量" )
```

### 2.2 显式声明 DMA 与网络段（防止 orphan 段漂移！）

> **本项目真实踩坑记录**：
> 在 `STM32H743-ThreadX-NetXDuo_Demo` 中，`bsp_eth.c` 使用 `.RxDescripSection` / `.TxDescripSection`，`app_eth.c` 使用 `.NetXPoolSection`，但 `STM32H743XX_FLASH.ld` 只定义了空的 `.dma_buffer` 段，漏掉了上述三个段。
> 实查 `build/STM32H743-ThreadX-NetXDuo_Demo.map` 发现它们作为 orphan 段被链接到了 AXI SRAM（`0x24000280`、`0x2400bd10`、`0x2400bd70`），而非 `RAM_D2`（`0x30000000`）！当前仅因 `MPU_REGION_NUMBER1` 覆盖了 `0x24000000` 起 64 KB 非 Cache 区而"侥幸未炸"，一旦前面 `.data`/`.bss` 增长超过 64 KB，描述符和包池就会滑入 Cache 区导致 ETH DMA 数据损坏。

**正确写法**（参考 `STM32H7_ThreadX_NetxDuo/STM32CubeIDE/STM32H743XIHX_FLASH.ld`）：

```ld
.tcp_sec (NOLOAD) :
{
  . = ABSOLUTE(0x30000000);
  *(.RxDescripSection)

  . = ABSOLUTE(0x30000600);
  *(.TxDescripSection)

  . = ABSOLUTE(0x30000800);
  *(.NetXPoolSection)

  . = ALIGN(32);
} >RAM_D2
```

注意：
1. 若描述符数量（`ETH_RX_DESC_CNT` / `ETH_TX_DESC_CNT`）增大，必须重新核对 `0x30000000` / `0x30000600` / `0x30000800` 偏移是否重叠，建议在 `.ld` 中加 `ASSERT` 校验边界。
2. `(NOLOAD)` 段**不会**在启动代码中自动清零，运行期代码必须在初始化前显式 `memset` 或由驱动完整赋值。
3. **每次改动 `.ld` 或新增带 `section(...)` 的变量后，必须搜索生成的 `.map` 文件核对最终地址与大小！**

---

## 3. MPU 配置规范

### 3.1 推荐策略表（Cortex-M7）

| 场景 | TEX | C | B | S | DisableExec | 说明 |
|---|---|---|---|---|---|---|
| AXI SRAM 常规代码/数据（高性能） | `TEX_LEVEL1` | `1` | `1` | `0` | 按需（仅放数据时 `DISABLE`） | Normal, Write-back, Read/Write Allocate |
| 常规非 Cache 共享缓冲（DMA 友好） | `TEX_LEVEL1` | `0` | `0` | `1` | `DISABLE` | Normal, Non-cacheable, Shareable |
| ETH DMA 描述符区（严格保序） | `TEX_LEVEL0` | `0` | `1` | `0` | `DISABLE` | Device, Non-cacheable, Bufferable |
| FMC 扩展 IO（如 74HC574） | `TEX_LEVEL0` | `0` | `1` | `0` | `DISABLE` | 禁止开 Cache，否则会产生重复 CS/WE 信号 |
| 强序外设/寄存器 | `TEX_LEVEL2` | `0` | `0` | `0` | `DISABLE` | Strongly Ordered / Device Non-cacheable |

### 3.2 批量配置，避免瞬时窗口

- 所有 Region 必须在**同一次** `HAL_MPU_Disable()` 与 `HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT)` 之间完成配置（参考 `Demo/bsp.c`），避免像野火 `bsp_mpu.c` 那样每次配置单个 Region 都开关一次 MPU。
- `BaseAddress` 必须被 `Size` 整除（如 32 KB 对齐 `0x8000`，256 KB 对齐 `0x40000`）。
- 启用 D-Cache 后，确保 MPU Region 大小完整覆盖整个 DMA 描述符 + NetX 包池区间（例如 32 个描述符 + 30 个 1536B 包 ≈ 48 KB，**32 KB Region 会覆盖不足**，应至少设为 64 KB / 128 KB / 256 KB）。

---

## 4. L1 D-Cache 一致性规则

STM32H7 D-Cache 行大小为 **32 字节**（`__SCB_DCACHE_LINE_SIZE`）。

### 策略优先级

1. **首选**：将 DMA 描述符与缓冲区放入 MPU 已配置为 Non-cacheable 的 `RAM_D2` / `RAM_D3` 专属段，从根源消除 Cache 维护开销与漏刷 bug。
2. **次选（当 DMA 缓冲必须位于 Cacheable 内存时）**：
   - 缓冲区起始地址**必须** 32 字节对齐（`__attribute__((aligned(32)))`）。
   - 缓冲区大小**必须**向上取整为 32 字节的整数倍，防止 `Invalidate` 误清相邻变量！
   - **发送前（CPU → DMA）**：`SCB_CleanDCache_by_Addr(addr, aligned_size);`
   - **接收后（DMA → CPU）**：`SCB_InvalidateDCache_by_Addr(addr, aligned_size);`
   - **NetX 包池若可 Cache**：在 `nx_user.h` 中将 `NX_PACKET_ALIGNMENT` 设为 `32U`。

> **本项目真实踩坑记录**：
> 野火 `30-ADC电压采集/User/adc/bsp_adc.c` 中 `ADC_ConvertedValue` 为 2 字节 `uint16_t`，在回调里调用 `SCB_InvalidateDCache_by_Addr((uint32_t*)&ADC_ConvertedValue, sizeof(ADC_ConvertedValue))`（传了 2 字节）。由于失效操作按 32 字节整行生效，若同缓存行内存在其他未写回变量，会被直接丢弃修改！正确做法是按 32 字节对齐并按 32 字节填充数组（或放入 Non-cacheable 段）。

---

## 5. 跨编译器段放置模板

当模块需要同时兼容 GCC、IAR 和 Keil AC5/AC6 时，统一采用条件宏（不要直接裸写 `__attribute__((at(...)))`）：

```c
#if defined(__ICCARM__)
#pragma location = ".dma_buffer"
#pragma data_alignment = 32
static uint8_t s_dma_buf[DMA_BUF_SIZE];
#elif defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050)
static uint8_t s_dma_buf[DMA_BUF_SIZE]
    __attribute__((section(".dma_buffer"), aligned(32)));
#elif defined(__CC_ARM)
__align(32) static uint8_t s_dma_buf[DMA_BUF_SIZE]
    __attribute__((section(".dma_buffer")));
#elif defined(__GNUC__)
static uint8_t s_dma_buf[DMA_BUF_SIZE]
    __attribute__((section(".dma_buffer"), aligned(32)));
#else
#error "Unsupported compiler for DMA section placement"
#endif
```
