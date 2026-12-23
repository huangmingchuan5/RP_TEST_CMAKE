/*
 * retarget.c —— GCC (newlib-nano) 下把 printf 重定向到板级调试串口
 *
 * 原 Keil(AC6/microlib) 工程是在 gd_bsp_usart.c 里重写 fputc() 实现 printf 重定向：
 *     HAL_UART_Transmit(&Printhandle(=usart1handle), &ch, 1, 1000);
 * GCC/newlib 的 printf 不走 fputc，而是走 syscalls.c 的 _write() -> __io_putchar()，
 * 因此这里按同样的方式实现 __io_putchar()，不修改原业务代码。
 */
#include "stm32h7xx_hal.h"

/* gd_bsp_usart.c 中定义：UART_HandleTypeDef usart1handle = {0}; */
extern UART_HandleTypeDef usart1handle;

int __io_putchar(int ch)
{
    uint8_t c = (uint8_t)ch;
    HAL_UART_Transmit(&usart1handle, &c, 1, 1000);
    return ch;
}

int __io_getchar(void)
{
    return -1; /* 未启用标准输入 */
}
