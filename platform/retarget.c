/*
 * retarget.c —— GCC (newlib-nano) 下把 printf 重定向到调试串口 USART1
 *
 * newlib 的 printf 通过 syscalls.c 的 _write() -> __io_putchar() 输出，
 * 这里实现 __io_putchar() 直接调用 HAL_UART_Transmit(&huart1, ...)。
 * （公司 Keil 工程用 MicroLIB 的 fputc，定义在 BSP/bsp_uart.c，GCC 下改由本文件完成）
 */
#include "stm32l4xx_hal.h"
#include "bsp_uart.h"

int __io_putchar(int ch)
{
    uint8_t c = (uint8_t)ch;
    HAL_UART_Transmit(&huart1, &c, 1, 1000);
    return ch;
}

int __io_getchar(void)
{
    return -1; /* 未启用标准输入 */
}
