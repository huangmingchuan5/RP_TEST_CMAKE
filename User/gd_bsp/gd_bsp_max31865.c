/*
*********************************************************************************************************
*
*   模块名称 : max31865 RTD驱动模块
*   文件名称 : gd_bsp_max31865.c
*   版    本 : V1.0
*   说    明 : 驱动max31865芯片.
*
*   修改记录 :
*       版本号  日期         作者       说明
*       V1.0    2024-07-31 gongdivip   正式发布
*       V1.1
*
*   Copyright (C), 2021-2030
*
*********************************************************************************************************
*/
#include "includes.h"
#include "gd_bsp_max31865.h"

SPI_HandleTypeDef hspi4;

/****************************************************************************
* 名    称：gd_InitMAX31865Hard
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：无
****************************************************************************/
static void gd_InitMAX31865Hard(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

	__HAL_RCC_GPIOE_CLK_ENABLE();
	__HAL_RCC_GPIOI_CLK_ENABLE();
	__HAL_RCC_SPI4_CLK_ENABLE();

	PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_SPI4;
	PeriphClkInitStruct.Spi45ClockSelection = RCC_SPI45CLKSOURCE_D2PCLK1;
	if(HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}

	/**SPI4 GPIO Configuration
	PE2     ------> SPI4_SCK
	PE5     ------> SPI4_MISO
	PE6     ------> SPI4_MOSI
	*/
	GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_5 | GPIO_PIN_6;
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	GPIO_InitStruct.Alternate = GPIO_AF5_SPI4;
	HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

	GPIO_InitStruct.Pin   = GPIO_PIN_4;
	GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull  = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

	GPIO_InitStruct.Pin   = ADG708_A0 | ADG708_A1 | ADG708_A2;
	GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull  = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(ADG708_A0_GPIO_PORT, &GPIO_InitStruct);

	gd_ChannelSelectADG708(1);
	MAX31865_NSS_SET(MAX31865_LOW);

	hspi4.Instance = SPI4;
	hspi4.Init.Mode = SPI_MODE_MASTER;
	hspi4.Init.Direction = SPI_DIRECTION_2LINES;
	hspi4.Init.DataSize = SPI_DATASIZE_8BIT;
	hspi4.Init.CLKPolarity = SPI_POLARITY_HIGH;
	hspi4.Init.CLKPhase = SPI_PHASE_2EDGE;
	hspi4.Init.NSS = SPI_NSS_SOFT;
	hspi4.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_32;
	hspi4.Init.FirstBit = SPI_FIRSTBIT_MSB;
	hspi4.Init.TIMode = SPI_TIMODE_DISABLE;
	hspi4.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
	hspi4.Init.CRCPolynomial = 0x0;
	hspi4.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
	hspi4.Init.NSSPolarity = SPI_NSS_POLARITY_LOW;
	hspi4.Init.FifoThreshold = SPI_FIFO_THRESHOLD_01DATA;
	hspi4.Init.TxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
	hspi4.Init.RxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
	hspi4.Init.MasterSSIdleness = SPI_MASTER_SS_IDLENESS_00CYCLE;
	hspi4.Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
	hspi4.Init.MasterReceiverAutoSusp = SPI_MASTER_RX_AUTOSUSP_DISABLE;
	hspi4.Init.MasterKeepIOState = SPI_MASTER_KEEP_IO_STATE_DISABLE;
	hspi4.Init.IOSwap = SPI_IO_SWAP_DISABLE;

	if(HAL_SPI_Init(&hspi4) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}
}

/****************************************************************************
* 名    称：gd_InitMAX31865
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：无
****************************************************************************/
void gd_InitMAX31865(void)
{
	gd_InitMAX31865Hard();

#if 0
	MAX31865_SB_Write(0x80, 0xC1); /* 二线、四线配置 */
#else
	MAX31865_SB_Write(0x80, 0xD1); /* 三线配置 */
#endif
}

/****************************************************************************
* 名    称：gd_ChannelSelectADG708
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：无
****************************************************************************/
void gd_ChannelSelectADG708(uint8_t _ucChannel)
{
	/*
		A2  A1  A0    EN     Switch
	     x   x   x     0       N
	     0   0   0     1       1
	     0   0   1     1       2
	     0   1   0     1       3
	     0   1   1     1       4
	     1   0   0     1       5
	     1   0   1     1       6
	     1   1   0     1       7
	     1   1   1     1       8
	*/
	switch(_ucChannel)
	{
	case 1:
		ADG708_A2_SET(ADG708_LOW);
		ADG708_A1_SET(ADG708_LOW);
		ADG708_A0_SET(ADG708_LOW);
		break;
	case 2:
		ADG708_A2_SET(ADG708_LOW);
		ADG708_A1_SET(ADG708_LOW);
		ADG708_A0_SET(ADG708_HIG);
		break;
	case 3:
		ADG708_A2_SET(ADG708_LOW);
		ADG708_A1_SET(ADG708_HIG);
		ADG708_A0_SET(ADG708_LOW);
		break;
	case 4:
		ADG708_A2_SET(ADG708_LOW);
		ADG708_A1_SET(ADG708_HIG);
		ADG708_A0_SET(ADG708_HIG);
		break;
	case 5:
		ADG708_A2_SET(ADG708_HIG);
		ADG708_A1_SET(ADG708_LOW);
		ADG708_A0_SET(ADG708_LOW);
		break;
	case 6:
		ADG708_A2_SET(ADG708_HIG);
		ADG708_A1_SET(ADG708_LOW);
		ADG708_A0_SET(ADG708_HIG);
		break;
	case 7:
		ADG708_A2_SET(ADG708_HIG);
		ADG708_A1_SET(ADG708_HIG);
		ADG708_A0_SET(ADG708_LOW);
		break;
	case 8:
		ADG708_A2_SET(ADG708_HIG);
		ADG708_A1_SET(ADG708_HIG);
		ADG708_A0_SET(ADG708_HIG);
		break;
	default:
		ADG708_A2_SET(ADG708_LOW);
		ADG708_A1_SET(ADG708_LOW);
		ADG708_A0_SET(ADG708_LOW);
		break;
	}
}

/****************************************************************************
* 名    称：gd_MAX31865GetTempture
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：无
****************************************************************************/
float gd_MAX31865GetTempture(void)
{
	unsigned int data;
	float Rt;
	float Rt0 = 100; /* PT100 */
	float Z1, Z2, Z3, Z4, temp;
	float a = 3.9083e-3;
	float b = -5.775e-7;
	float rpoly;

//	MAX31865_Write(0x80, 0xD3);
	data = MAX31865_SB_Read(0x01) << 8;
	data |= MAX31865_SB_Read(0x02);
	data >>= 1; //去掉Fault位
	//printf("Read=0x%02X\r\n",data);
	Rt = (float)data / 32768.0f * RREF;

	//printf("Rt=0x%.1f\r\n",Rt);
	/*************根据数据手册编写**********/
	Z1 = -a;
	Z2 = a * a - 4 * b;
	Z3 = 4 * b / Rt0;
	Z4 = 2 * b;

	temp = Z2 + Z3 * Rt;
	temp = (sqrt(temp) + Z1) / Z4;

	if(temp >= 0) return temp;

	rpoly = Rt;
	temp = -242.02;
	temp += 2.2228 * rpoly;
	rpoly *= Rt;  // square
	temp += 2.5859e-3 * rpoly;
	rpoly *= Rt;  // ^3
	temp -= 4.8260e-6 * rpoly;
	rpoly *= Rt;  // ^4
	temp -= 2.8183e-8 * rpoly;
	rpoly *= Rt;  // ^5
	temp += 1.5243e-10 * rpoly;

	return temp;
}

static uint8_t MAX31865_SB_Read(uint8_t addr)//SPI Single-Byte Read
{
	uint8_t read;
	
	MAX31865_NSS_SET(MAX31865_LOW);
	HAL_SPI_Transmit(&hspi4, &addr, 1, 60);
	HAL_SPI_Receive(&hspi4, &read, 1, 60);
	MAX31865_NSS_SET(MAX31865_HIG);
	return read;
}

static void MAX31865_SB_Write(uint8_t addr, uint8_t wdata) //SPI Single-Byte Write
{
	uint8_t dat[2];
	
	dat[0] = addr;
	dat[1] = wdata;
	MAX31865_NSS_SET(MAX31865_LOW);
	HAL_SPI_Transmit(&hspi4, dat, 2, 60);
	MAX31865_NSS_SET(MAX31865_HIG);
}

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
