 
#include "includes.h"
#include "gd_bsp_exti.h"

/* H750XBH6的PA0和PA0_C共用EXTI0外部中断源，且是两个独立的焊盘，
	   通过一个模拟开关连接到片上外设，为了避免干扰，使用时需要切换 
	 PA0 ------> EXTI0 
	 HAL_SYSCFG_AnalogSwitchConfig(SYSCFG_SWITCH_PA0, SYSCFG_SWITCH_PA0_CLOSE);
	 HAL_SYSCFG_AnalogSwitchConfig(SYSCFG_SWITCH_PC2, SYSCFG_SWITCH_PC2_CLOSE);		 
*/

 /**
  * @brief  配置 PA0 为线中断口，并设置中断优先级
  * @param  无
  * @retval 无
  */
void EXTI_SampleTrg_Config(void)
{
	GPIO_InitTypeDef GPIO_InitStructure; 
	
	/*开启外部中断的GPIO口时钟*/
	SampleTrg_INT_GPIO_CLK_ENABLE();
	/* 选择外部中断的触发引脚 */ 
	GPIO_InitStructure.Pin = SampleTrg_INT_GPIO_PIN;
	/* 设置引脚为输入模式,下降沿触发 */ 
	GPIO_InitStructure.Mode = GPIO_MODE_IT_FALLING;	    		
	/* 下降沿触发，需要设置引脚上拉 */
	GPIO_InitStructure.Pull = GPIO_PULLUP;
	/* 设置引脚工作速度等级 */
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	/* 使用上面的结构体初始化外部中断引脚 */
	HAL_GPIO_Init(SampleTrg_INT_GPIO_PORT, &GPIO_InitStructure); 
	/* 配置 EXTI 中断源 到触发引脚、配置中断优先级*/
	HAL_NVIC_SetPriority(SampleTrg_INT_EXTI_IRQ, 2, 0);
//	/* 使能中断 */
//	HAL_NVIC_EnableIRQ(SampleTrg_INT_EXTI_IRQ);
//	/* 关闭中断 */
//	HAL_NVIC_DisableIRQ(SampleTrg_INT_EXTI_IRQ);
}

void SampleTrg_IRQHandler(void)
{
//	/* 确保是否产生了EXTI Line中断 */
//	if(__HAL_GPIO_EXTI_GET_IT(SampleTrg_INT_GPIO_PIN) != SET) 
//	{	
//			printf("EXTI Line Error!\r\n");
//	}   	
	
	 /* 调用中断处理函数,清除中断标志位 */
	HAL_GPIO_EXTI_IRQHandler(SampleTrg_INT_GPIO_PIN);       
	/* 清除中断标志位 */
	__HAL_GPIO_EXTI_CLEAR_IT(SampleTrg_INT_GPIO_PIN); 		
	
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) 
{
	if(GPIO_Pin == SampleTrg_INT_GPIO_PIN) 
	{
		/* 外部中断触发事件 */
		AD7768_ExtiTrgSample();

		//AD7768_64kSample();
  }
}



/*********************************************END OF FILE**********************/
