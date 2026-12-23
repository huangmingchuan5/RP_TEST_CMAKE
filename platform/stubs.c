/*
 * stubs.c —— GCC 构建下的占位符号
 *
 * 背景：原 Keil(AC6) 工程链接时，gd_bsp_can.c 目标文件因无人调用而被 armlink 死代码消除，
 *       所以 HAL_FDCAN_RxFifo0Callback 里引用的 QueueCanRecv 并未暴露为未定义符号。
 *       GCC 下启动文件向量表中的 FDCAN1_IT0_IRQHandler 强符号会让该文件被保留，
 *       从而报 undefined reference to `QueueCanRecv`。
 *
 * 处理：此处仅给 QueueCanRecv 一个占位定义，保证与 Keil 版一致的可链接基线；
 *       注意 main.c 目前并未创建该队列，CAN 接收功能正式启用时应在 main.c 中用
 *       tx_queue_create(&QueueCanRecv, ...) 创建真实队列，并删除本占位定义。
 */
#include "tx_api.h"

TX_QUEUE QueueCanRecv;
