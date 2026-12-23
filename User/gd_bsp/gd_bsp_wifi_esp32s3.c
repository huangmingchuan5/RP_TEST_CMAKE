/*
*********************************************************************************************************
*
*   模块名称 : ESP32-S3-WROOM-1U模块驱动程序
*   文件名称 : gd_bsp_wifi_esp32s3.c
*   版    本 : V1.0
*   说    明 : 无
*
*   修改记录 :
*       版本号  日期         作者        说明
*       V1.0    2024-08-08 gongdivip   正式发布
*       V1.1
*
*   Copyright (C), 2022-2033
*
*********************************************************************************************************
*/
#include "gd_bsp_wifi_esp32s3.h"

SPI_HandleTypeDef hspi1;
DMA_HandleTypeDef hdma_spi1_rx;
DMA_HandleTypeDef hdma_spi1_tx;

WifiConfig_T g_tWifiConfigDefault = 
{
	.ucaConfigHead   = "AT+CONFIG",
	.ucaWifiSSID     = "HUAWEI_DPL",
	.ucaWifiPWD      = "asdf1234",
	.ucWifiAuthMode  = 3,
	.ucaServerIP[0]  = "192.168.3.23",
	.ucaServerIP[1]  = "192.168.3.23",
	.ucaServerIP[2]  = "192.168.3.23",	
	.usServerPort[0] = 22222,		
	.usServerPort[1] = 33333,	
	.usServerPort[2] = 12345,		
	.ucaLocalIP      = "192.168.3.118",	
	.ucaLocalMASK    = "255.255.255.0",	
	.ucaLocalGETWAY  = "192.168.3.1",	
	.ucaLocalDNS     = "8.8.8.8"	
};

WifiConfig_T g_tWifiConfig = {0};
WifiSta_T g_tWifiSta = {0};
	
/****************************************************************************
* 名    称: gd_InitWifiHard
* 功    能: 无
* 入口参数: 无
* 出口参数: 无
* 说    明: 无
* 调用方法: 无
****************************************************************************/
static void gd_InitWifiHard(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};

	WIFI_ENABLE_GPIO_CLK_ENABLE();
	WIFI_INT0_GPIO_CLK_ENABLE();

	GPIO_InitStruct.Pin   = WIFI_ENABLE_PIN;
	GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull  = GPIO_PULLDOWN;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(WIFI_ENABLE_GPIO_PORT, &GPIO_InitStruct);

//	GPIO_InitStruct.Pin   = WIFI_NSS_PIN;
//	GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
//	GPIO_InitStruct.Pull  = GPIO_PULLUP;
//	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
//	HAL_GPIO_Init(WIFI_NSS_GPIO_PORT, &GPIO_InitStruct);


	/* 创建握手线外部中断引脚，默认电平上拉，上升沿触发 */
	GPIO_InitStruct.Pin   = WIFI_INT0_PIN;
	GPIO_InitStruct.Mode  = GPIO_MODE_IT_RISING;
	GPIO_InitStruct.Pull  = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	HAL_GPIO_Init(WIFI_INT0_GPIO_PORT, &GPIO_InitStruct);

	/* 配置 EXTI 中断源 到 MDINTR 引脚、配置中断优先级*/
	HAL_NVIC_SetPriority(EXTI1_IRQn, 0, 0);

	/* 清除中断标志位 */
	__HAL_GPIO_EXTI_CLEAR_IT(WIFI_INT0_PIN);

	/* 使能中断 */
	HAL_NVIC_EnableIRQ(EXTI1_IRQn);

	WIFI_ENABLE_CLOSE();
	
	tx_thread_sleep(50);
	
	WIFI_ENABLE_OPEN();
}

void EXTI1_IRQHandler(void)
{
	if(__HAL_GPIO_EXTI_GET_IT(WIFI_INT0_PIN) != RESET)
	{	
		tx_semaphore_put(&SemaphoreWifiSend);
		
		__HAL_GPIO_EXTI_CLEAR_IT(WIFI_INT0_PIN);
	}
}

/****************************************************************************
* 名    称: gd_InitWifiSPI
* 功    能: 无
* 入口参数: 无
* 出口参数: 无
* 说    明: 无
* 调用方法: 无
****************************************************************************/
static void gd_InitWifiSPI(void)
{
	/* 设置SPI参数 */
	hspi1.Instance               = SPI1;                   	   /* 例化SPI */
	hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;    /* 设置波特率 SPI_BAUDRATEPRESCALER_2—5.219M/S SPI_BAUDRATEPRESCALER_4—2.625M/S SPI_BAUDRATEPRESCALER_8—1.312M/S */
	hspi1.Init.Direction         = SPI_DIRECTION_2LINES;       /* 全双工 */
	hspi1.Init.CLKPhase          = SPI_PHASE_1EDGE;            /* 配置时钟相位 第一个跳变沿数据被采样 */
	hspi1.Init.CLKPolarity       = SPI_POLARITY_LOW;           /* 配置时钟极性 */
	hspi1.Init.DataSize          = SPI_DATASIZE_8BIT;      	   /* 设置数据宽度 */
	hspi1.Init.FirstBit          = SPI_FIRSTBIT_MSB;           /* 数据传输先传高位 */
	hspi1.Init.TIMode            = SPI_TIMODE_DISABLE;     	   /* 禁止TI模式  */
	hspi1.Init.CRCCalculation    = SPI_CRCCALCULATION_DISABLE; /* 禁止CRC */
	hspi1.Init.CRCPolynomial     = 7;                          /* 禁止CRC后，此位无效 */
	hspi1.Init.CRCLength         = SPI_CRC_LENGTH_8BIT;        /* 禁止CRC后，此位无效 */
	hspi1.Init.FifoThreshold     = SPI_FIFO_THRESHOLD_16DATA;  /* 设置FIFO大小是一个数据项 */

	hspi1.Init.NSS                     = SPI_NSS_HARD_OUTPUT;         		    /* 片选引脚 */
	hspi1.Init.NSSPMode                = SPI_NSS_PULSE_DISABLE;    			    /* 关闭脉冲输出 */
	hspi1.Init.NSSPolarity             = SPI_NSS_POLARITY_LOW;                  /* 低电平有效 */
	hspi1.Init.MasterSSIdleness        = SPI_MASTER_SS_IDLENESS_02CYCLE;        /* MSS, 插入到NSS有效边沿和第一个数据开始之间的额外延迟，单位SPI时钟周期个数 */
	hspi1.Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE; /* MIDI, 两个连续数据帧之间插入的最小时间延迟，单位SPI时钟周期个数 */

	hspi1.Init.MasterKeepIOState = SPI_MASTER_KEEP_IO_STATE_ENABLE; /* 禁止SPI后，SPI相关引脚保持当前状态 */
	hspi1.Init.Mode 			 = SPI_MODE_MASTER;          	    /* SPI工作在主控模式 */

	/* 复位配置 */
	if(HAL_SPI_DeInit(&hspi1) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}

	/* 初始化配置 */
	if(HAL_SPI_Init(&hspi1) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}
}

void HAL_SPI_MspInit(SPI_HandleTypeDef* spiHandle)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

	if(spiHandle->Instance == SPI1)
	{
		PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_SPI1;
		PeriphClkInitStruct.Spi123ClockSelection = RCC_SPI123CLKSOURCE_PLL;
		if(HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
		{
			Error_Handler(__FILE__, __LINE__);
		}

		__HAL_RCC_SPI1_CLK_ENABLE();

		__HAL_RCC_GPIOB_CLK_ENABLE();
		__HAL_RCC_GPIOG_CLK_ENABLE();
		/**SPI1 GPIO Configuration
		PG10     ------> SPI1_NSS
		PB3      ------> SPI1_SCK
		PB4      ------> SPI1_MISO
		PB5      ------> SPI1_MOSI
		*/
		GPIO_InitStruct.Pin = GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5;
		GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
		GPIO_InitStruct.Pull = GPIO_PULLUP;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
		GPIO_InitStruct.Alternate = GPIO_AF5_SPI1;
		HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

		GPIO_InitStruct.Pin = GPIO_PIN_10;
		HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

		/* SPI1 DMA Init */
		__HAL_RCC_DMA2_CLK_ENABLE();

		/* SPI1_RX Init */
		hdma_spi1_rx.Instance                 = DMA2_Stream2;            /* 例化使用的DMA数据流 */
		hdma_spi1_rx.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;    /* FIFO*/
		hdma_spi1_rx.Init.FIFOThreshold       = DMA_FIFO_THRESHOLD_FULL; /* 禁止FIFO此位不起作用，用于设置阀值 */
		hdma_spi1_rx.Init.MemBurst            = DMA_MBURST_SINGLE;	     /* 禁止FIFO此位不起作用，用于存储器突发 */
		hdma_spi1_rx.Init.PeriphBurst         = DMA_PBURST_SINGLE;	     /* 禁止FIFO此位不起作用，用于外设突发 */
		hdma_spi1_rx.Init.Request             = DMA_REQUEST_SPI1_RX;     /* 请求类型 */
		hdma_spi1_rx.Init.Direction           = DMA_PERIPH_TO_MEMORY;    /* 传输方向从外设到存储器 */
		hdma_spi1_rx.Init.PeriphInc           = DMA_PINC_DISABLE;        /* 外设地址自增禁止 */
		hdma_spi1_rx.Init.MemInc              = DMA_MINC_ENABLE;         /* 存储器地址自增使能 */
		hdma_spi1_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;     /* 外设数据传输位宽选择字节，即8bit */
		hdma_spi1_rx.Init.MemDataAlignment    = DMA_MDATAALIGN_BYTE;     /* 存储器数据传输位宽选择字节，即8bit */
		hdma_spi1_rx.Init.Mode                = DMA_NORMAL;              /* 正常模式 */
		hdma_spi1_rx.Init.Priority            = DMA_PRIORITY_HIGH;       /* 优先级高 */

		if(HAL_DMA_DeInit(&hdma_spi1_rx) != HAL_OK)
		{
			Error_Handler(__FILE__, __LINE__);
		}

		if(HAL_DMA_Init(&hdma_spi1_rx) != HAL_OK)
		{
			Error_Handler(__FILE__, __LINE__);
		}

		__HAL_LINKDMA(spiHandle, hdmarx, hdma_spi1_rx);

		/* SPI2_TX Init */
		hdma_spi1_tx.Instance                 = DMA2_Stream3;            /* 例化使用的DMA数据流 */
		hdma_spi1_tx.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;    /* FIFO*/
		hdma_spi1_tx.Init.FIFOThreshold       = DMA_FIFO_THRESHOLD_FULL; /* 禁止FIFO此位不起作用，用于设置阀值 */
		hdma_spi1_tx.Init.MemBurst            = DMA_MBURST_SINGLE;	     /* 禁止FIFO此位不起作用，用于存储器突发 */
		hdma_spi1_tx.Init.PeriphBurst         = DMA_PBURST_SINGLE;	     /* 禁止FIFO此位不起作用，用于外设突发 */
		hdma_spi1_tx.Init.Request             = DMA_REQUEST_SPI1_TX;     /* 请求类型 */
		hdma_spi1_tx.Init.Direction           = DMA_MEMORY_TO_PERIPH;    /* 传输方向是从存储器到外设 */
		hdma_spi1_tx.Init.PeriphInc           = DMA_PINC_DISABLE;        /* 外设地址自增禁止 */
		hdma_spi1_tx.Init.MemInc              = DMA_MINC_ENABLE;         /* 存储器地址自增使能 */
		hdma_spi1_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;     /* 外设数据传输位宽选择字节，即8bit */
		hdma_spi1_tx.Init.MemDataAlignment    = DMA_MDATAALIGN_BYTE;     /* 存储器数据传输位宽选择字节，即8bit */
		hdma_spi1_tx.Init.Mode                = DMA_NORMAL;              /* 正常模式 */
		hdma_spi1_tx.Init.Priority            = DMA_PRIORITY_HIGH;       /* 优先级低 */

		/* 复位DMA */
		if(HAL_DMA_DeInit(&hdma_spi1_tx) != HAL_OK)
		{
			Error_Handler(__FILE__, __LINE__);
		}

		/* 初始化DMA */
		if(HAL_DMA_Init(&hdma_spi1_tx) != HAL_OK)
		{
			Error_Handler(__FILE__, __LINE__);
		}

		/* 关联DMA句柄到SPI */
		__HAL_LINKDMA(spiHandle, hdmatx, hdma_spi1_tx);
		
		/* 配置DMA接收中断 */
		HAL_NVIC_SetPriority(DMA2_Stream2_IRQn, 0, 0);
		HAL_NVIC_EnableIRQ(DMA2_Stream2_IRQn);

		/* 配置DMA发送中断 */
		HAL_NVIC_SetPriority(DMA2_Stream3_IRQn, 0, 0);
		HAL_NVIC_EnableIRQ(DMA2_Stream3_IRQn);

		/* 配置SPI中断 */
		HAL_NVIC_SetPriority(SPI1_IRQn, 0, 0);
		HAL_NVIC_EnableIRQ(SPI1_IRQn);
	}
}

void HAL_SPI_MspDeInit(SPI_HandleTypeDef* spiHandle)
{
	if(spiHandle->Instance == SPI1)
	{
		__HAL_RCC_SPI1_CLK_DISABLE();

		/**SPI1 GPIO Configuration
		PG10     ------> SPI1_NSS
		PB3      ------> SPI1_SCK
		PB4      ------> SPI1_MISO
		PB5      ------> SPI1_MOSI
		*/
		HAL_GPIO_DeInit(GPIOB, GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5);
		HAL_GPIO_DeInit(GPIOG, GPIO_PIN_10);
		/* SPI1 DMA DeInit */
		HAL_DMA_DeInit(spiHandle->hdmarx);
		HAL_DMA_DeInit(spiHandle->hdmatx);

		/* SPI1 interrupt Deinit */
		HAL_NVIC_DisableIRQ(SPI1_IRQn);
	}
}

void SPI1_IRQHandler(void)
{
	HAL_SPI_IRQHandler(&hspi1);
}

void DMA2_Stream2_IRQHandler(void)
{
	HAL_DMA_IRQHandler(&hdma_spi1_rx);
}

void DMA2_Stream3_IRQHandler(void)
{
	HAL_DMA_IRQHandler(&hdma_spi1_tx);
}

/*
*********************************************************************************************************
*	函 数 名: gd_Wifi_WaitResponse
*	功能说明: 等待WIFI返回指定的应答字符串, 可以包含任意字符。只要接收齐全即可返回。
*	形    参: _pAckStr : 应答的字符串， 长度不得超过255
*			 _usTimeOut : 命令执行超时，0表示一直等待. >０表示超时时间，单位1ms
*   返 回 值: -1：失败
*              0：成功
*********************************************************************************************************
*/
static int8_t gd_Wifi_WaitResponse(char *_pAckStr, uint16_t _usTimeOut, uint8_t *_pRxBuf, uint16_t *_pRxLen)
{
	uint32_t len;
	int8_t ret;

	UINT ret_tx;
	pUartData_T ptWifiATData = {0};

	len = strlen(_pAckStr);

	if(len > 255)
	{
		return -1;
	}

	if(_usTimeOut > 0)
	{
		while(1)
		{
			ret_tx = tx_queue_receive(&QueueWifiATRecv, &ptWifiATData, _usTimeOut);
			if(ret_tx == TX_SUCCESS)
			{
//				log_trace("%s --> Recv Data Bytes = %d", __func__, ptWifiATData->usBytes);
//				for(uint16_t j = 0; j < ptWifiATData->usBytes; j++)
//					printf("%.2X ", ptWifiATData->ucaData[j]);
//				printf("\r\n");

				//log_trace("%s", &ptWifiATData->ucaData);

				if(ptWifiATData->ucCom == 0x04)
				{
					ret = memcmp(_pAckStr, (char *)ptWifiATData->ucaData, len);
					if(ret == 0)
					{
						memcpy(_pRxBuf, ptWifiATData->ucaData, ptWifiATData->usBytes);
						*_pRxLen = ptWifiATData->usBytes;

						return 0; /* 收到指定的应答数据，返回成功 */
					}
					else
						return -3; /* 未收到指定的数据 */
				}
			}
			else
			{
				return -2; /* 超时 */
			}
		}
	}
	else
		return -5;
}

/*
*********************************************************************************************************
*   函 数 名: gd_Wifi_CHECKSTART
*   功能说明: 检查WIFI模块是否启动成功
*   形    参: _ucErrTimes
*   返 回 值: -1：失败
*              0：成功
*********************************************************************************************************
*/
static int8_t gd_Wifi_CHECKSTART(void)
{
	int8_t ret = 0;
	uint8_t RxBuf[64] = {0};
	uint16_t RxBufLen = 0;

	if(gd_Wifi_WaitResponse("Wifi is running.", 20000, RxBuf, &RxBufLen) < 0)
	{
		//g_tWifiSta.eAtTxOrRx = AT_TX;
		ret = -1;
	}
	else
	{
		g_tWifiSta.eAtTxOrRx = AT_TX;
		log_info("%s --> Successful.", __func__);
		log_info("%d:%s", RxBufLen, RxBuf);
	}

	return ret;
}

/*
*********************************************************************************************************
*   函 数 名: gd_Wifi_CHECKAT
*   功能说明: 确认WIFI模块是否处于AT模式
*   形    参: _ucErrTimes
*   返 回 值: -1：失败
*              0：成功
*********************************************************************************************************
*/
static int8_t gd_Wifi_CHECKAT(uint8_t _ucErrTimes)
{
	int8_t ret = 0;
	uint8_t RxBuf[64] = {0};
	uint16_t RxBufLen = 0;

	if(g_tWifiSta.eAtTxOrRx == AT_TX)
	{
		g_tWifiSta.eAtTxOrRx = AT_RX; /* 切换AT指令状态为”允许接收AT指令“ */
START:
		WifiSend((uint8_t *)"AT", 2);
		if(gd_Wifi_WaitResponse("Ok.", 3000, RxBuf, &RxBufLen) < 0)
		{
			/* 3次失败容错 */
			_ucErrTimes--;
			if(_ucErrTimes > 0)
				goto START;
			else
			{
				g_tWifiSta.eAtTxOrRx = AT_TX;
				ret = -2;
			}
		}
		else
		{
			g_tWifiSta.eAtTxOrRx = AT_TX;
			log_info("%s --> Successful.", __func__);
			log_info("%d,%s", RxBufLen, RxBuf);
		}
	}
	else
		ret = -1;

	return ret;
}

/*
****************************************************************************
* 函 数 名： gd_Wifi_CONFIG
* 功能说明： 初始化WIFI通信参数
* 形    参： 无
* 返 回 值： 无
****************************************************************************
*/  
static int8_t gd_Wifi_CONFIG(uint8_t _ucErrTimes)
{
	int8_t ret = 0;
	uint8_t RxBuf[64] = {0};
	uint16_t RxBufLen = 0;
	
	/* 指令头 */
	strcpy((char *)g_tWifiConfig.ucaConfigHead, "AT+CONFIG");

#if 0	
	/* WIFI */
	strcpy((char *)g_tWifiConfig.ucaWifiSSID, "TP-LINK_213");
	strcpy((char *)g_tWifiConfig.ucaWifiPWD, "asdf1234");
	g_tWifiConfig.ucWifiAuthMode = 3;
	/* 服务器 */
	strcpy((char *)g_tWifiConfig.ucaServerIP[0], "192.168.1.138");
	g_tWifiConfig.usServerPort[0] = 22222;
	strcpy((char *)g_tWifiConfig.ucaServerIP[1], "192.168.1.138");
	g_tWifiConfig.usServerPort[1] = 33333;
	strcpy((char *)g_tWifiConfig.ucaServerIP[2], "123.456.789.012");
	g_tWifiConfig.usServerPort[2] = 12345;
	/* 本地 */
	strcpy((char *)g_tWifiConfig.ucaLocalIP, "192.168.1.223");
	strcpy((char *)g_tWifiConfig.ucaLocalMASK, "255.255.255.0");
	strcpy((char *)g_tWifiConfig.ucaLocalGETWAY, "192.168.1.1");
	strcpy((char *)g_tWifiConfig.ucaLocalDNS, "192.168.1.1");
#endif

#if 0
	/* WIFI */
	strcpy((char *)g_tWifiConfig.ucaWifiSSID, "HUAWEI_DPL");
	strcpy((char *)g_tWifiConfig.ucaWifiPWD, "asdf1234");
	g_tWifiConfig.ucWifiAuthMode = 3;

	/* 服务器 */
	strcpy((char *)g_tWifiConfig.ucaServerIP[0], "192.168.3.23");
	g_tWifiConfig.usServerPort[0] = 22222;

	strcpy((char *)g_tWifiConfig.ucaServerIP[1], "192.168.3.23");
	g_tWifiConfig.usServerPort[1] = 33333;

	strcpy((char *)g_tWifiConfig.ucaServerIP[2], "123.456.789.012");
	g_tWifiConfig.usServerPort[2] = 12345;

	/* 本地 */
	strcpy((char *)g_tWifiConfig.ucaLocalIP, "192.168.3.118");
	strcpy((char *)g_tWifiConfig.ucaLocalMASK, "255.255.255.0");
	strcpy((char *)g_tWifiConfig.ucaLocalGETWAY, "192.168.3.1");
	strcpy((char *)g_tWifiConfig.ucaLocalDNS, "192.168.3.1");
#endif

#if 0
	/* WIFI */
	strcpy((char *)g_tWifiConfig.ucaWifiSSID, "helloworld");
	strcpy((char *)g_tWifiConfig.ucaWifiPWD, "helloworld");
	g_tWifiConfig.ucWifiAuthMode = 3;

	/* 服务器 */
	strcpy((char *)g_tWifiConfig.ucaServerIP[0], "192.168.31.232");
	g_tWifiConfig.usServerPort[0] = 22222;

	strcpy((char *)g_tWifiConfig.ucaServerIP[1], "192.168.31.232");
	g_tWifiConfig.usServerPort[1] = 33333;

	strcpy((char *)g_tWifiConfig.ucaServerIP[2], "123.456.789.012");
	g_tWifiConfig.usServerPort[2] = 12345;

	/* 本地 */
	strcpy((char *)g_tWifiConfig.ucaLocalIP, "192.168.31.101");
	strcpy((char *)g_tWifiConfig.ucaLocalMASK, "255.255.255.0");
	strcpy((char *)g_tWifiConfig.ucaLocalGETWAY, "192.168.31.1");
	strcpy((char *)g_tWifiConfig.ucaLocalDNS, "192.168.31.1");
#endif	

#if 1
	/* WIFI */
	strcpy((char *)g_tWifiConfig.ucaWifiSSID, "WIFI6-2.4G-A1");
	strcpy((char *)g_tWifiConfig.ucaWifiPWD, "12345678");
	g_tWifiConfig.ucWifiAuthMode = 2;

	/* 服务器 */
	strcpy((char *)g_tWifiConfig.ucaServerIP[0], "192.168.18.175");
	g_tWifiConfig.usServerPort[0] = 22222;

	strcpy((char *)g_tWifiConfig.ucaServerIP[1], "192.168.18.175");
	g_tWifiConfig.usServerPort[1] = 33333;
     strcpy((char *)g_tWifiConfig.ucaServerIP[2], "123.456.789.012"); 

	/* 本地 */
	strcpy((char *)g_tWifiConfig.ucaLocalIP, "192.168.18.130");
	strcpy((char *)g_tWifiConfig.ucaLocalMASK, "255.255.255.0");
	strcpy((char *)g_tWifiConfig.ucaLocalGETWAY, "192.168.18.1");
	strcpy((char *)g_tWifiConfig.ucaLocalDNS, "8.8.8.8");
#endif	

	if(g_tWifiSta.eAtTxOrRx == AT_TX)
	{
		g_tWifiSta.eAtTxOrRx = AT_RX; /* 切换AT指令状态为”允许接收AT指令“ */
START:
		WifiSend((uint8_t *)&g_tWifiConfig.ucaConfigHead, sizeof(WifiConfig_T));
		//log_trace("%s --> sizeof(WifiConfig_T) = %d", __func__, sizeof(WifiConfig_T));
		
		if(gd_Wifi_WaitResponse("Wifi config ok.", 3000, RxBuf, &RxBufLen) < 0)
		{
			/* 3次失败容错 */
			_ucErrTimes--;
			if(_ucErrTimes > 0)
				goto START;
			else
			{
				g_tWifiSta.eAtTxOrRx = AT_TX;
				ret = -2;
			}
		}
		else
		{
			g_tWifiSta.eAtTxOrRx = AT_TX;
			log_info("%s --> Successful.", __func__);
			log_info("%d,%s", RxBufLen, RxBuf);
		}
	}
	else
		ret = -1;
	
	return ret;
}

/*
*********************************************************************************************************
*   函 数 名: gd_Wifi_EXAT
*   功能说明: 设置WIFI退出AT指令模式
*   形    参: _ucErrTimes
*   返 回 值: -1：失败
*              0：成功
*********************************************************************************************************
*/
static int8_t gd_Wifi_EXAT(uint8_t _ucErrTimes)
{
	int8_t ret = 0;
	uint8_t RxBuf[64] = {0};
	uint16_t RxBufLen = 0;

	if(g_tWifiSta.eAtTxOrRx == AT_TX)
	{
		g_tWifiSta.eAtTxOrRx = AT_RX; /* 切换AT指令状态为”允许接收AT指令“ */
START:
		WifiSend((uint8_t *)"AT+EXAT", 7);
		if(gd_Wifi_WaitResponse("Wifi exit AT mode.", 2000, RxBuf, &RxBufLen) < 0)
		{
			/* 3次失败容错 */
			_ucErrTimes--;
			if(_ucErrTimes > 0)
				goto START;
			else
			{
				g_tWifiSta.eAtTxOrRx = AT_TX;
				ret = -2;
			}
		}
		else
		{
			g_tWifiSta.eAtTxOrRx = AT_NO;
			log_info("%s --> Successful.", __func__);
			log_info("%d,%s", RxBufLen, RxBuf);
		}
	}
	else
		ret = -1;

	return ret;
}

/*
*********************************************************************************************************
*   函 数 名: gd_InitWifi
*   功能说明: 初始化WIFI模块
*   形    参: 无
*   返 回 值: 无
*********************************************************************************************************
*/
int8_t gd_InitWifi(void)
{
	int8_t ret = 0;

	g_tWifiSta.eAtTxOrRx = AT_RX;
	g_tWifiSta.bWifiConnected = _false_;
	g_tWifiSta.bSocket0Connected = _false_; 
	g_tWifiSta.bSocket1Connected = _false_; 
	
	gd_InitWifiHard();
	gd_InitWifiSPI();
	
	if(gd_Wifi_CHECKSTART())
	{
		if(gd_Wifi_CHECKSTART())
		{
			ret = -1;
			goto RETURN;
		}
	}

	if(gd_Wifi_CHECKAT(3))
	{
		ret = -2;
		goto RETURN;
	}

	if(gd_Wifi_CONFIG(3))
	{
		ret = -3;
		goto RETURN;
	}

	if(gd_Wifi_EXAT(3))
	{
		ret = -4;
		goto RETURN;
	}
	
RETURN:
	return ret;
}


/*
*********************************************************************************************************
*	函 数 名: HAL_SPI_TxRxCpltCallback，HAL_SPI_ErrorCallback
*	功能说明: SPI数据传输完成回调和传输错误回调
*	形    参: SPI_HandleTypeDef 类型指针变量
*	返 回 值: 无
*********************************************************************************************************
*/
void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi)
{
//	if(hspi == &hspi1)
//	{
//		HAL_SPI_DMAStop(&hspi1);
//	}
}

void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi)
{
	printf("333\r\n");
}

void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *hspi)
{
	printf("444\r\n");
}


/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
