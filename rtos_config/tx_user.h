/*
 * tx_user.h —— ThreadX 内核配置（L431 Cortex-M4）
 */
#ifndef __TX_USER_H__
#define __TX_USER_H__

/* 系统节拍 1000Hz = 1ms（必须与 tx_initialize_low_level.S 中 SYSTICK_CYCLES 一致） */
#ifndef TX_TIMER_TICKS_PER_SECOND
#define TX_TIMER_TICKS_PER_SECOND   1000
#endif

/* 定时器到期处理在定时器线程（默认），保持跨中断安全的处理能力 */

#endif /* __TX_USER_H__ */
