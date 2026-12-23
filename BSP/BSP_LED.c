#include "stm32h7xx_hal.h"
#include "BSP_LED.h"

void LED_GPIO_Config(void)
{
    LED_GPIO_CLK_ENABLE();
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pin = LED_PIN;
    GPIO_InitStruct.Pull = GPIO_PULLUP;             //娑撳﹥濯烘�涙�匡拷銈呭彠闂傜拲ED 閿涘湢ED娴ｅ海鏁搁獮宕囧仯娴滐拷閿涳拷
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

    HAL_GPIO_Init(LED_GPIO_PORT, &GPIO_InitStruct);

    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_PIN, GPIO_PIN_SET);        //閸掓繂锟藉��瀵查崗鍫濆彠闂傜拲ED
}