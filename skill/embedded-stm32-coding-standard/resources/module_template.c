/**
 * @file    app_module_template.c
 * @brief   标准嵌入式模块实现骨架（符合 .clang-format 与 ThreadX 规范）
 */
#include "app_module_template.h"
#include <stddef.h>
#include <string.h>

#define APP_MODULE_THREAD_PRIO       12U
#define APP_MODULE_THREAD_STACK_SIZE 2048U
#define APP_MODULE_PERIOD_TICKS      (TX_TIMER_TICKS_PER_SECOND)

static TX_THREAD s_thread;
static uint64_t s_thread_stack[APP_MODULE_THREAD_STACK_SIZE /
                               sizeof(uint64_t)];
static TX_MUTEX s_lock;
static struct app_module_status s_status;
static uint8_t s_inited;

static void app_module_entry(ULONG thread_input);

/**
 * @brief  工作线程入口
 * @param  thread_input 未使用
 */
static void app_module_entry(ULONG thread_input)
{
    (void)thread_input;

    for (;;) {
        if (tx_mutex_get(&s_lock, TX_WAIT_FOREVER) == TX_SUCCESS) {
            s_status.counter++;
            (void)tx_mutex_put(&s_lock);
        }
        (void)tx_thread_sleep(APP_MODULE_PERIOD_TICKS);
    }
}

/**
 * @brief  初始化模块并创建后台线程
 * @return TX_SUCCESS 或 ThreadX 错误码
 */
UINT app_module_init(void)
{
    UINT status;

    if (s_inited != 0U) {
        return TX_SUCCESS;
    }

    memset(&s_status, 0, sizeof(s_status));

    status = tx_mutex_create(&s_lock, "app module lock", TX_INHERIT);
    if (status != TX_SUCCESS) {
        return status;
    }

    status = tx_thread_create(&s_thread,
                              "App Module",
                              app_module_entry,
                              0U,
                              s_thread_stack,
                              sizeof(s_thread_stack),
                              APP_MODULE_THREAD_PRIO,
                              APP_MODULE_THREAD_PRIO,
                              TX_NO_TIME_SLICE,
                              TX_DONT_START);
    if (status != TX_SUCCESS) {
        (void)tx_mutex_delete(&s_lock);
        return status;
    }

    s_status.ready = 1U;
    s_inited = 1U;
    status = tx_thread_resume(&s_thread);
    if (status != TX_SUCCESS) {
        s_inited = 0U;
        s_status.ready = 0U;
        (void)tx_thread_terminate(&s_thread);
        (void)tx_thread_delete(&s_thread);
        (void)tx_mutex_delete(&s_lock);
        return status;
    }

    return TX_SUCCESS;
}

/**
 * @brief  线程安全地读取当前状态快照
 * @param  out 输出指针
 * @return TX_SUCCESS / TX_PTR_ERROR / TX_NOT_AVAILABLE
 */
UINT app_module_get_status(struct app_module_status *out)
{
    UINT status;

    if (out == NULL) {
        return TX_PTR_ERROR;
    }
    if (s_inited == 0U) {
        return TX_NOT_AVAILABLE;
    }

    status = tx_mutex_get(&s_lock, TX_WAIT_FOREVER);
    if (status != TX_SUCCESS) {
        return status;
    }

    *out = s_status;
    (void)tx_mutex_put(&s_lock);
    return TX_SUCCESS;
}
