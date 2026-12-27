/**
 * @file    app_module_template.h
 * @brief   模块功能一句话摘要
 *
 * @par Public API
 *      - app_module_init        初始化模块资源并创建工作线程
 *      - app_module_get_status  获取当前只读状态快照（线程安全）
 *
 * @par Internal API
 *      无（若需仅供协作者调用的内部接口，统一使用 _app_module_* 前缀）
 */
#ifndef APP_MODULE_TEMPLATE_H
#define APP_MODULE_TEMPLATE_H

#include <stdint.h>
#include "tx_api.h"

#ifdef __cplusplus
extern "C" {
#endif

/** 默认超时时间（毫秒） */
#define APP_MODULE_TIMEOUT_DEFAULT_MS 3000U

/**
 * @brief  对外状态快照（定长字段，按需加 _Static_assert 锁定持久化布局）
 */
struct app_module_status {
    uint32_t counter;
    uint8_t ready;
    uint8_t reserved[3];
};

_Static_assert(sizeof(struct app_module_status) == 8,
               "app_module_status size drift");

/**
 * @brief  初始化模块并创建后台线程
 * @return TX_SUCCESS 或 ThreadX 错误码
 * @note   仅在 ThreadX 启动任务完成 OS 适配后调用一次；重复调用为 no-op
 */
UINT app_module_init(void);

/**
 * @brief  线程安全地读取当前状态快照
 * @param  out 输出指针，不可为 NULL
 * @return TX_SUCCESS / TX_PTR_ERROR / TX_NOT_AVAILABLE
 */
UINT app_module_get_status(struct app_module_status *out);

#ifdef __cplusplus
}
#endif

#endif /* APP_MODULE_TEMPLATE_H */
