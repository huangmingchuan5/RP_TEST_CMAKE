#include "stm32h7xx_hal.h"
#include "BSP_KEY.h"


void Key_GPIO_Config(void)
{
	KEY_GPIO_CLK_ENABLE();
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pin = KEY_PIN;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.Pull = GPIO_NOPULL;

	HAL_GPIO_Init(KEY_GPIO_PORT, &GPIO_InitStruct);
}


//閹碉拷閹诲繑瀵滈柨锟�
uint8_t Key_Scan(GPIO_TypeDef* GPIOx, uint16_t GPIO_PIN)
{
	if(HAL_GPIO_ReadPin(KEY_GPIO_PORT, KEY_PIN) == KEY_ON)			
	{
		HAL_Delay(KEY_DEBOUCE_TIME);											//濞戝牊濮�

		if(HAL_GPIO_ReadPin(KEY_GPIO_PORT, KEY_PIN) == KEY_ON)
		{
			while (HAL_GPIO_ReadPin(KEY_GPIO_PORT, KEY_PIN));		//缁涘�婄窡闁插﹥鏂�
		}

		return KEY_ON;
	}
	return KEY_OFF;

}