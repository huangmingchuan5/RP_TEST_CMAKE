/**
 * @file    bsp_led.c
 * @brief   
 * @author  残橘子
 */
#include "includes.h"

volatile uint8_t  g_led_state = 0u;      /* 1=LED点亮, 0=LED熄灭 */
void LED_GPIO_Config(void)
{
    LED_GPIO_CLK_ENABLE();
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pin = LED_PIN;
    GPIO_InitStruct.Pull = GPIO_PULLUP;           
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

    HAL_GPIO_Init(LED_GPIO_PORT, &GPIO_InitStruct);

    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_PIN, GPIO_PIN_SET);        
}

void LED_SetState(uint8_t on)       // 0 --> 打开（g_led_state == 0）
{
    g_led_state = on ? 1u : 0u;
    if (g_led_state)
    {
        LED_ON;    /* PA2 低电平点亮 */
    }
    else
    {
        LED_OFF;   /* PA2 高电平熄灭 */
    }
}