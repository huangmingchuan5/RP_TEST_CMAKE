/*
*********************************************************************************************************
*
*   模块名称 : TMP112驱动模块
*   文件名称 : gd_bsp_tmp112.c
*   版    本 : V1.0
*   说    明 : 驱动TMP112芯片.
*
*   修改记录 :
*       版本号  日期         作者       说明
*       V1.0    2025-09-16 gongdivip   正式发布
*       V1.1
*
*   Copyright (C), 2021-2030
*
*********************************************************************************************************
*/
#include "includes.h"
#include "gd_bsp_tmp112.h"

I2C_HandleTypeDef hi2c3;

/****************************************************************************
* 名    称：gd_InitTMP112Hard
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：无
****************************************************************************/
static void gd_InitTMP112Hard(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOH_CLK_ENABLE();
    __HAL_RCC_I2C3_CLK_ENABLE();
	
    /**I2C3 GPIO Configuration
    PH7     ------> I2C3_SCL
    PH8     ------> I2C3_SDA
    */
    GPIO_InitStruct.Pin       = GPIO_PIN_7 | GPIO_PIN_8;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF4_I2C3;
    HAL_GPIO_Init(GPIOH, &GPIO_InitStruct);

	hi2c3.Instance = I2C3;
	hi2c3.Init.Timing = 0x00200B2B;
	hi2c3.Init.OwnAddress1 = 0;
	hi2c3.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
	hi2c3.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
	hi2c3.Init.OwnAddress2 = 0;
	hi2c3.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
	hi2c3.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
	hi2c3.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
	
	if (HAL_I2C_Init(&hi2c3) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}
	
	/** Configure Analogue filter
	*/
	if (HAL_I2CEx_ConfigAnalogFilter(&hi2c3, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}

	/** Configure Digital filter
	*/
	if (HAL_I2CEx_ConfigDigitalFilter(&hi2c3, 0) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}	
}

void HAL_I2C_MspDeInit(I2C_HandleTypeDef* i2cHandle)
{
	if(i2cHandle->Instance==I2C3)
	{
		/* Peripheral clock disable */
		__HAL_RCC_I2C3_CLK_DISABLE();

		/**I2C3 GPIO Configuration
		PH7     ------> I2C3_SCL
		PH8     ------> I2C3_SDA
		*/
		HAL_GPIO_DeInit(GPIOH, GPIO_PIN_7);
		HAL_GPIO_DeInit(GPIOH, GPIO_PIN_8);
	}
}

/****************************************************************************
* 名    称：gd_InitTMP112
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：无
****************************************************************************/
void gd_InitTMP112(void)
{
	gd_InitTMP112Hard();
	
	gd_TMP112ConfigMode(TMP112_CONVERSION_MODE);
}

/*
*********************************************************************************************************
*	函 数 名：gd_TMP112ConfigMode
*	功能说明：配置TMP112工作模式
*	形    参：TMP112_CONVERSION_MODE-连续转换模式；TMP112_SHUTDOWN_MODE-停机模式
*	返 回 值：无
*********************************************************************************************************
*/
void gd_TMP112ConfigMode(uint8_t _ucMode)
{
	uint8_t RegValue[3] = {TMP112_CONFIG_REG, _ucMode, TMP112_CONVERSION_RATE_8HZ};
	
	// 写配置寄存器
	HAL_I2C_Master_Transmit(&hi2c3, TMP112_WRITE_ADDR, RegValue, 3, HAL_MAX_DELAY);
}

/*
*********************************************************************************************************
*	函 数 名：gd_TMP112GetTempture
*	功能说明：读取TMP112温度
*	形    参：无
*	返 回 值：温度数据
*********************************************************************************************************
*/
float gd_TMP112GetTempture(void)
{
	uint8_t ucTempRegAddr = TMP112_TEMP_REG; // 温度寄存器地址
	uint8_t ucaTempData[2] = {0x00, 0x00};   // 用于存储读取的温度数据
	uint8_t ucMSB = 0;
	uint8_t ucLSB = 0;
	int16_t sRawData = 0;
	int16_t sTemp12Bit = 0;	
    int16_t sTempRaw;                        // 原始温度数据
    float Temperature;                       // 实际温度值
	
	/* 读取温度寄存器 */
	HAL_I2C_Master_Transmit(&hi2c3, TMP112_WRITE_ADDR, &ucTempRegAddr, 1, HAL_MAX_DELAY);
	HAL_I2C_Master_Receive(&hi2c3,  TMP112_READ_ADDR , ucaTempData,    2, HAL_MAX_DELAY);

//	printf("0x%2X%2X\r\n", ucaTempData[1], ucaTempData[0]);

#if 0	
	/* 1. 获取两个温度字节 */
	ucMSB = ucaTempData[0];
	ucLSB = ucaTempData[1];
	/* 2. 组合成16位数据 */	
	sRawData = (ucMSB << 8) | ucLSB;
	/* 3. 右移4位，获取12位温度数据 */	
	sTemp12Bit = sRawData >> 4;
	/* 4. 处理负数：如果12位数据的最高位是1（即值大于2047），则它是负数 */
	if(sTemp12Bit > 2047)
	{
		sTemp12Bit -=4096; /* 4096=2^12 */
	}
	/* 5. 乘以分辨率，得到摄氏度 */	
	Temperature = sTemp12Bit * 0.0625;

	log_info("The current temperature is %.2f℃", Temperature);	
	
#else 	
	/* 将读取的数据转换为温度值 */
	sTempRaw = (ucaTempData[0] << 4) | (ucaTempData[1] >> 4);
	if (sTempRaw > 0x7FF) 
	{
		sTempRaw |= 0xF000; // 处理负数
	}
	
	Temperature = sTempRaw * 0.0625; // 转换为摄氏度
#endif
	
	return Temperature;
}

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
