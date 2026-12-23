/*
 * gcc_compat.h —— Keil/ARMCC 关键字在 GCC 下的兼容定义
 * 由 CMake 通过 -include 强制包含，仅影响编译，不改动原业务源码。
 */
#ifndef __GCC_COMPAT_H__
#define __GCC_COMPAT_H__

/* ARMCC: __packed struct {...}  ->  GCC: __attribute__((__packed__)) struct {...} */
#ifndef __packed
#define __packed __attribute__((__packed__))
#endif

#endif /* __GCC_COMPAT_H__ */
