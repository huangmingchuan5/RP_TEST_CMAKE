/*
*********************************************************************************************************
*
*   模块名称 : USART通信驱动模块
*   文件名称 : gd_bsp_usart.c
*   版    本 : V1.0
*   说    明 : 驱动USART总线.
*
*   修改记录 :
*       版本号  日期         作者       说明
*       V1.0    2021-07-26 gongdivip   正式发布
*       V1.1
*
*   Copyright (C), 2021-2030
*
*********************************************************************************************************
*/
#include "includes.h"
#include "gd_bsp_usart.h"

#if OPEN_USART1 == 1
UsartRecv_T           tUsart1Recv = {0};
UART_HandleTypeDef    usart1handle = {0};
DMA_HandleTypeDef     usart1_hdma_rx = {0};
#endif
#if OPEN_USART2 == 1
UsartRecv_T           tUsart2Recv = {0};
UART_HandleTypeDef    usart2handle = {0};
DMA_HandleTypeDef     usart2_hdma_rx = {0};
#endif
#if OPEN_USART3 == 1
UsartRecv_T           tUsart3Recv = {0};
UART_HandleTypeDef    usart3handle = {0};
DMA_HandleTypeDef     usart3_hdma_rx = {0};
#endif
#if OPEN_UART4 == 1
UsartRecv_T           tUart4Recv = {0};
UART_HandleTypeDef    uart4handle = {0};
DMA_HandleTypeDef     uart4_hdma_rx = {0};
#endif
#if OPEN_UART5 == 1
UsartRecv_T           tUart5Recv = {0};
UART_HandleTypeDef    uart5handle = {0};
DMA_HandleTypeDef     uart5_hdma_rx = {0};
#endif
#if OPEN_USART6 == 1
UsartRecv_T           tUsart6Recv = {0};
UART_HandleTypeDef    usart6handle = {0};
DMA_HandleTypeDef     usart6_hdma_rx = {0};
#endif
#if OPEN_UART7 == 1
UsartRecv_T           tUart7Recv = {0};
UART_HandleTypeDef    uart7handle = {0};
DMA_HandleTypeDef     uart7_hdma_rx = {0};
#endif
#if OPEN_UART8 == 1
UsartRecv_T           tUart8Recv = {0};
UART_HandleTypeDef    uart8handle = {0};
DMA_HandleTypeDef     uart8_hdma_rx = {0};
#endif

/*
****************************************************************************
* 函 数 名： gd_UsartStart
* 功能说明： 无
* 形    参： 无
* 返 回 值： 无
****************************************************************************
*/
void gd_UsartStart(UART_HandleTypeDef *huart, uint32_t _ulTimeoutValue)
{
	/*
		HAL_UART_ReceiverTimeout_Config函数中第2个参数是超时判断阈值，其时间单位为 (1/串口波特率)秒；
	*/
	HAL_UART_ReceiverTimeout_Config(huart, _ulTimeoutValue);
	HAL_UART_EnableReceiverTimeout(huart);
	__HAL_UART_DISABLE_IT(huart, UART_IT_ERR);
	__HAL_UART_DISABLE_IT(huart, UART_IT_PE);

	/*Enable the TIMEOUT Interrupt*/
	__HAL_UART_ENABLE_IT(huart, UART_IT_RTO);

#if OPEN_USART1
	if(huart->Instance == usart1handle.Instance)
		HAL_UART_Receive_DMA(huart, tUsart1Recv.Buf, USART_RECV_BUF_SIZE);
#endif
#if OPEN_USART2
	else if(huart->Instance == usart2handle.Instance)
		HAL_UART_Receive_DMA(huart, tUsart2Recv.Buf, USART_RECV_BUF_SIZE);
#endif
#if OPEN_USART3
	else if(huart->Instance == usart3handle.Instance)
		HAL_UART_Receive_DMA(huart, tUsart3Recv.Buf, USART_RECV_BUF_SIZE);
#endif
#if OPEN_UART4
	else if(huart->Instance == uart4handle.Instance)
		HAL_UART_Receive_DMA(huart, tUart4Recv.Buf, USART_RECV_BUF_SIZE);
#endif
#if OPEN_UART5
	else if(huart->Instance == uart5handle.Instance)
		HAL_UART_Receive_DMA(huart, tUart5Recv.Buf, USART_RECV_BUF_SIZE);
#endif
#if OPEN_USART6
	else if(huart->Instance == usart6handle.Instance)
		HAL_UART_Receive_DMA(huart, tUsart6Recv.Buf, USART_RECV_BUF_SIZE);
#endif
#if OPEN_UART7
	else if(huart->Instance == uart7handle.Instance)
		HAL_UART_Receive_DMA(huart, tUart7Recv.Buf, USART_RECV_BUF_SIZE);
#endif
#if OPEN_UART8
	else if(huart->Instance == uart8handle.Instance)
		HAL_UART_Receive_DMA(huart, tUart8Recv.Buf, USART_RECV_BUF_SIZE);
#endif
}

/*
****************************************************************************
* 函 数 名： gd_HAL_UART_DMAStopRx
* 功能说明： 无
* 形    参： 无
* 返 回 值： 无
****************************************************************************
*/
static HAL_StatusTypeDef gd_HAL_UART_DMAStopRx(UART_HandleTypeDef *huart)
{
	/* Stop UART DMA Rx request if ongoing */
	if((huart->RxState == HAL_UART_STATE_BUSY_RX) &&
	        (HAL_IS_BIT_SET(huart->Instance->CR3, USART_CR3_DMAR)))
	{
		CLEAR_BIT(huart->Instance->CR3, USART_CR3_DMAR);
		/* Abort the UART DMA Rx channel */
		if(huart->hdmarx != NULL)
		{
			HAL_DMA_Abort(huart->hdmarx);
		}
		//UART_EndRxTransfer(huart);
		/* Disable RXNE, PE and ERR (Frame error, noise error, overrun error) interrupts */
		CLEAR_BIT(huart->Instance->CR1, (USART_CR1_RXNEIE | USART_CR1_PEIE));
		CLEAR_BIT(huart->Instance->CR3, USART_CR3_EIE);
		/* At end of Rx process, restore huart->RxState to Ready */
		huart->RxState = HAL_UART_STATE_READY;
	}
	return HAL_OK;
}

/*
****************************************************************************
* 函 数 名：gd_UsartRecvTimeout
* 功能说明：无
* 形    参：无
* 返 回 值：无
****************************************************************************
*/
UartData_T tWifiATData = {0};
static void gd_UsartRecvTimeout(UART_HandleTypeDef *huart)
{
	uint16_t i = 0;
	uint8_t ret_tx = 0;

	if((__HAL_UART_GET_FLAG(huart, UART_FLAG_RTOF) != RESET))
	{
#if OPEN_USART1
		if(huart->Instance == usart1handle.Instance)
		{
			__HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_RTOF);
			i = huart->Instance->ISR;
			i = huart->Instance->RDR;
			i = __HAL_DMA_GET_COUNTER(huart->hdmarx); /* 剩余 */
			gd_HAL_UART_DMAStopRx(huart);

			tUsart1Recv.usBufRecvBytes = USART_RECV_BUF_SIZE - i; /* 接收到的数据长度 */

			if(i != USART_RECV_BUF_SIZE)  /* 有数据 */
				gd_UsartRxCpltCallback(&tUsart1Recv);
			else
				__HAL_UART_CLEAR_OREFLAG(huart);

			gd_UsartStart(huart, USART1TIMEOUT);
		}
#endif
#if OPEN_USART2
		else if(huart->Instance == usart2handle.Instance)
		{
			__HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_RTOF);
			i = huart->Instance->ISR;
			i = huart->Instance->RDR;
			i = __HAL_DMA_GET_COUNTER(huart->hdmarx); /* 剩余 */
			gd_HAL_UART_DMAStopRx(huart);

			tUsart2Recv.usBufRecvBytes = USART_RECV_BUF_SIZE - i; /* 接收到的数据长度 */

			if(i != USART_RECV_BUF_SIZE)  /* 有数据 */
				gd_UsartRxCpltCallback(&tUsart2Recv);
			else
				__HAL_UART_CLEAR_OREFLAG(huart);

			gd_UsartStart(huart, USART2TIMEOUT);
		}
#endif
#if OPEN_USART3
		else if(huart->Instance == usart3handle.Instance)
		{
			__HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_RTOF);
			i = huart->Instance->ISR;
			i = huart->Instance->RDR;
			i = __HAL_DMA_GET_COUNTER(huart->hdmarx); /* 剩余 */
			gd_HAL_UART_DMAStopRx(huart);

			tUsart3Recv.usBufRecvBytes = USART_RECV_BUF_SIZE - i; /* 接收到的数据长度 */

			if(i != USART_RECV_BUF_SIZE)  /* 有数据 */
				gd_UsartRxCpltCallback(&tUsart3Recv);
			else
				__HAL_UART_CLEAR_OREFLAG(huart);

			gd_UsartStart(huart, USART3TIMEOUT);
		}
#endif
#if OPEN_UART4
		else if(huart->Instance == uart4handle.Instance)
		{
			__HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_RTOF);
			i = huart->Instance->ISR;
			i = huart->Instance->RDR;
			i = __HAL_DMA_GET_COUNTER(huart->hdmarx); /* 剩余 */
			gd_HAL_UART_DMAStopRx(huart);

			tUart4Recv.usBufRecvBytes = USART_RECV_BUF_SIZE - i; /* 接收到的数据长度 */

//			printf("usart_type[%d/%d]:%s\r\n", 0x04, tUart4Recv.usBufRecvBytes, tUart4Recv.Buf);
			
			if(i != USART_RECV_BUF_SIZE)  /* 有数据 */
				gd_UsartRxCpltCallback(&tUart4Recv);
			else
				__HAL_UART_CLEAR_OREFLAG(huart);

			gd_UsartStart(huart, UART4TIMEOUT);
		}
#endif
#if OPEN_UART5
		else if(huart->Instance == uart5handle.Instance)
		{
			__HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_RTOF);
			i = huart->Instance->ISR;
			i = huart->Instance->RDR;
			i = __HAL_DMA_GET_COUNTER(huart->hdmarx); /* 剩余 */
			gd_HAL_UART_DMAStopRx(huart);

			tUart5Recv.usBufRecvBytes = USART_RECV_BUF_SIZE - i; /* 接收到的数据长度 */

			if(i != USART_RECV_BUF_SIZE)  /* 有数据 */
				gd_UsartRxCpltCallback(&tUart5Recv);
			else
				__HAL_UART_CLEAR_OREFLAG(huart);

			gd_UsartStart(huart, UART5TIMEOUT);
		}
#endif
#if OPEN_USART6
		else if(huart->Instance == usart6handle.Instance)
		{
			__HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_RTOF);
			i = huart->Instance->ISR;
			i = huart->Instance->RDR;
			i = __HAL_DMA_GET_COUNTER(huart->hdmarx); /* 剩余 */
			gd_HAL_UART_DMAStopRx(huart);

			tUsart6Recv.usBufRecvBytes = USART_RECV_BUF_SIZE - i; /* 接收到的数据长度 */

			if(i != USART_RECV_BUF_SIZE)  /* 有数据 */
				gd_UsartRxCpltCallback(&tUsart6Recv);
			else
				__HAL_UART_CLEAR_OREFLAG(huart);

			gd_UsartStart(huart, USART6TIMEOUT);
		}
#endif
#if OPEN_UART7
		else if(huart->Instance == uart7handle.Instance)
		{
			__HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_RTOF);
			i = huart->Instance->ISR;
			i = huart->Instance->RDR;
			i = __HAL_DMA_GET_COUNTER(huart->hdmarx); /* 剩余 */
			gd_HAL_UART_DMAStopRx(huart);

			tUart7Recv.usBufRecvBytes = USART_RECV_BUF_SIZE - i; /* 接收到的数据长度 */

			if(i != USART_RECV_BUF_SIZE)  /* 有数据 */
				gd_UsartRxCpltCallback(&tUart7Recv);
			else
				__HAL_UART_CLEAR_OREFLAG(huart);

			gd_UsartStart(huart, UART7TIMEOUT);
		}
#endif
#if OPEN_UART8
		else if(huart->Instance == uart8handle.Instance)
		{
			__HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_RTOF);
			i = huart->Instance->ISR;
			i = huart->Instance->RDR;
			i = __HAL_DMA_GET_COUNTER(huart->hdmarx); /* 剩余 */
			gd_HAL_UART_DMAStopRx(huart);

			tUart8Recv.usBufRecvBytes = USART_RECV_BUF_SIZE - i; /* 接收到的数据长度 */

			if(i != USART_RECV_BUF_SIZE)  /* 有数据 */
				gd_UsartRxCpltCallback(&tUart8Recv);
			else
				__HAL_UART_CLEAR_OREFLAG(huart);

			gd_UsartStart(huart, UART8TIMEOUT);
		}
#endif
	}
}

/*
****************************************************************************
* 函 数 名：gd_UsartRxCpltCallback
* 功能说明：无
* 形    参：无
* 返 回 值：无
****************************************************************************
*/
UartData_T tUartData = {0};
static void gd_UsartRxCpltCallback(pUsartRecv_T _ptUsartRecv)
{
	uint8_t ret_tx;
	pUartData_T ptUartData;
	ptUartData = &tUartData;
	
#if OPEN_USART1
	if(_ptUsartRecv == &tUsart1Recv)
		ptUartData->ucCom = 0x01;
#endif
#if OPEN_USART2
	else if(_ptUsartRecv == &tUsart2Recv)
		ptUartData->ucCom = 0x02;
#endif
#if OPEN_USART3
	else if(_ptUsartRecv == &tUsart3Recv)
		ptUartData->ucCom = 0x03;
#endif
#if OPEN_UART4
	else if(_ptUsartRecv == &tUart4Recv)
		ptUartData->ucCom = 0x04;
#endif
#if OPEN_UART5
	else if(_ptUsartRecv == &tUart5Recv)
		ptUartData->ucCom = 0x05;
#endif
#if OPEN_USART6
	else if(_ptUsartRecv == &tUsart6Recv)
		ptUartData->ucCom = 0x06;
#endif
#if OPEN_UART7
	else if(_ptUsartRecv == &tUart7Recv)
		ptUartData->ucCom = 0x07;
#endif
#if OPEN_UART8
	else if(_ptUsartRecv == &tUart8Recv)
		ptUartData->ucCom = 0x08;
#endif
	
#if 0
	printf("usart_type[%d/%d]:%s\r\n", ptUartData->ucCom, _ptUsartRecv->usBufRecvBytes, _ptUsartRecv->Buf);
#endif
#if 0
	printf("\r\nusart_type[%d/%d] = ", ptUartData->ucCom, _ptUsartRecv->usBufRecvBytes);
	for (uint16_t i = 0; i < _ptUsartRecv->usBufRecvBytes; i++)
		printf("%.2X ", _ptUsartRecv->Buf[i]);
	printf("\r\n");
#endif

	ptUartData->usBytes = _ptUsartRecv->usBufRecvBytes;
	memcpy((void *)ptUartData->ucaData, _ptUsartRecv->Buf, _ptUsartRecv->usBufRecvBytes);

	ptUartData->ucaData[ptUartData->usBytes] = '\0';
	
	ret_tx = tx_queue_send(&QueueUartRecv, &ptUartData, TX_NO_WAIT);
	if (ret_tx == TX_SUCCESS)
	{
//			log_info("Send QueueUartRecv ok.");
	}		
	else
	{    
		log_error("%s --> Queue_UsartReceive Send Error(0x%.2X).", __func__, ret_tx);
	}			

	memset(_ptUsartRecv->Buf, 0, _ptUsartRecv->usBufRecvBytes);
	_ptUsartRecv->usBufRecvBytes = 0;
}

#if OPEN_USART1 == 1
/****************************************************************************
* 名    称：gd_InitUsart1DMA
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：内部配置
****************************************************************************/
static void gd_InitUsart1DMA(void)
{
	/* USART1 DMA Init */
	__HAL_RCC_DMA1_CLK_ENABLE();

	/* DMA interrupt init */
	/* DMA1_Stream0_IRQn interrupt configuration */
	HAL_NVIC_SetPriority(DMA1_Stream0_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(DMA1_Stream0_IRQn);

	/* USART1 DMA Init */
	/* USART1_RX Init */
	usart1_hdma_rx.Instance                 = DMA1_Stream0;
	usart1_hdma_rx.Init.Request             = DMA_REQUEST_USART1_RX;
	usart1_hdma_rx.Init.Direction           = DMA_PERIPH_TO_MEMORY;
	usart1_hdma_rx.Init.PeriphInc           = DMA_PINC_DISABLE;
	usart1_hdma_rx.Init.MemInc              = DMA_MINC_ENABLE;
	usart1_hdma_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
	usart1_hdma_rx.Init.MemDataAlignment    = DMA_MDATAALIGN_BYTE;
	usart1_hdma_rx.Init.Mode                = DMA_NORMAL; /* DMA_CIRCULAR */
	usart1_hdma_rx.Init.Priority            = DMA_PRIORITY_LOW;
	usart1_hdma_rx.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;

	if(HAL_DMA_Init(&usart1_hdma_rx) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}

	__HAL_LINKDMA(&usart1handle, hdmarx, usart1_hdma_rx);
}
#endif

#if OPEN_USART2 == 1
/****************************************************************************
* 名    称：gd_InitUsart2DMA
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：内部配置
****************************************************************************/
static void gd_InitUsart2DMA(void)
{
	__HAL_RCC_DMA1_CLK_ENABLE();

	HAL_NVIC_SetPriority(DMA1_Stream1_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(DMA1_Stream1_IRQn);

	usart2_hdma_rx.Instance                 = DMA1_Stream1;
	usart2_hdma_rx.Init.Request             = DMA_REQUEST_USART2_RX;
	usart2_hdma_rx.Init.Direction           = DMA_PERIPH_TO_MEMORY;
	usart2_hdma_rx.Init.PeriphInc           = DMA_PINC_DISABLE;
	usart2_hdma_rx.Init.MemInc              = DMA_MINC_ENABLE;
	usart2_hdma_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
	usart2_hdma_rx.Init.MemDataAlignment    = DMA_MDATAALIGN_BYTE;
	usart2_hdma_rx.Init.Mode                = DMA_NORMAL;
	usart2_hdma_rx.Init.Priority            = DMA_PRIORITY_LOW;
	usart2_hdma_rx.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;

	if(HAL_DMA_Init(&usart2_hdma_rx) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}

	__HAL_LINKDMA(&usart2handle, hdmarx, usart2_hdma_rx);
}
#endif

#if OPEN_USART3 == 1
/****************************************************************************
* 名    称：gd_InitUsart3DMA
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：内部配置
****************************************************************************/
static void gd_InitUsart3DMA(void)
{
	__HAL_RCC_DMA1_CLK_ENABLE();

	HAL_NVIC_SetPriority(DMA1_Stream2_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(DMA1_Stream2_IRQn);

	usart3_hdma_rx.Instance                 = DMA1_Stream2;
	usart3_hdma_rx.Init.Request             = DMA_REQUEST_USART3_RX;
	usart3_hdma_rx.Init.Direction           = DMA_PERIPH_TO_MEMORY;
	usart3_hdma_rx.Init.PeriphInc           = DMA_PINC_DISABLE;
	usart3_hdma_rx.Init.MemInc              = DMA_MINC_ENABLE;
	usart3_hdma_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
	usart3_hdma_rx.Init.MemDataAlignment    = DMA_MDATAALIGN_BYTE;
	usart3_hdma_rx.Init.Mode                = DMA_NORMAL;
	usart3_hdma_rx.Init.Priority            = DMA_PRIORITY_LOW;
	usart3_hdma_rx.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;

	if(HAL_DMA_Init(&usart3_hdma_rx) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}

	__HAL_LINKDMA(&usart3handle, hdmarx, usart3_hdma_rx);
}
#endif

#if OPEN_UART4 == 1
/****************************************************************************
* 名    称：gd_InitUart4DMA
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：内部配置
****************************************************************************/
static void gd_InitUart4DMA(void)
{
	__HAL_RCC_DMA1_CLK_ENABLE();

	HAL_NVIC_SetPriority(DMA1_Stream3_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(DMA1_Stream3_IRQn);

	uart4_hdma_rx.Instance                 = DMA1_Stream3;
	uart4_hdma_rx.Init.Request             = DMA_REQUEST_UART4_RX;
	uart4_hdma_rx.Init.Direction           = DMA_PERIPH_TO_MEMORY;
	uart4_hdma_rx.Init.PeriphInc           = DMA_PINC_DISABLE;
	uart4_hdma_rx.Init.MemInc              = DMA_MINC_ENABLE;
	uart4_hdma_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
	uart4_hdma_rx.Init.MemDataAlignment    = DMA_MDATAALIGN_BYTE;
	uart4_hdma_rx.Init.Mode                = DMA_NORMAL;
	uart4_hdma_rx.Init.Priority            = DMA_PRIORITY_LOW;
	uart4_hdma_rx.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;

	if(HAL_DMA_Init(&uart4_hdma_rx) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}

	__HAL_LINKDMA(&uart4handle, hdmarx, uart4_hdma_rx);
}
#endif

#if OPEN_UART5 == 1
/****************************************************************************
* 名    称：gd_InitUart5DMA
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：内部配置
****************************************************************************/
static void gd_InitUart5DMA(void)
{
	__HAL_RCC_DMA1_CLK_ENABLE();

	HAL_NVIC_SetPriority(DMA1_Stream4_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(DMA1_Stream4_IRQn);

	uart5_hdma_rx.Instance                 = DMA1_Stream4;
	uart5_hdma_rx.Init.Request             = DMA_REQUEST_UART5_RX;
	uart5_hdma_rx.Init.Direction           = DMA_PERIPH_TO_MEMORY;
	uart5_hdma_rx.Init.PeriphInc           = DMA_PINC_DISABLE;
	uart5_hdma_rx.Init.MemInc              = DMA_MINC_ENABLE;
	uart5_hdma_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
	uart5_hdma_rx.Init.MemDataAlignment    = DMA_MDATAALIGN_BYTE;
	uart5_hdma_rx.Init.Mode                = DMA_NORMAL;
	uart5_hdma_rx.Init.Priority            = DMA_PRIORITY_LOW;
	uart5_hdma_rx.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;

	if(HAL_DMA_Init(&uart5_hdma_rx) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}

	__HAL_LINKDMA(&uart5handle, hdmarx, uart5_hdma_rx);
}
#endif

#if OPEN_USART6 == 1
/****************************************************************************
* 名    称：gd_InitUsart6DMA
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：内部配置
****************************************************************************/
static void gd_InitUsart6DMA(void)
{
	__HAL_RCC_DMA1_CLK_ENABLE();

	HAL_NVIC_SetPriority(DMA1_Stream5_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(DMA1_Stream5_IRQn);

	usart6_hdma_rx.Instance                 = DMA1_Stream5;
	usart6_hdma_rx.Init.Request             = DMA_REQUEST_USART6_RX;
	usart6_hdma_rx.Init.Direction           = DMA_PERIPH_TO_MEMORY;
	usart6_hdma_rx.Init.PeriphInc           = DMA_PINC_DISABLE;
	usart6_hdma_rx.Init.MemInc              = DMA_MINC_ENABLE;
	usart6_hdma_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
	usart6_hdma_rx.Init.MemDataAlignment    = DMA_MDATAALIGN_BYTE;
	usart6_hdma_rx.Init.Mode                = DMA_NORMAL;
	usart6_hdma_rx.Init.Priority            = DMA_PRIORITY_LOW;
	usart6_hdma_rx.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;

	if(HAL_DMA_Init(&usart6_hdma_rx) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}

	__HAL_LINKDMA(&usart6handle, hdmarx, usart6_hdma_rx);
}
#endif

#if OPEN_UART7 == 1
/****************************************************************************
* 名    称：gd_InitUart7DMA
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：内部配置
****************************************************************************/
static void gd_InitUart7DMA(void)
{
	__HAL_RCC_DMA1_CLK_ENABLE();

	HAL_NVIC_SetPriority(DMA1_Stream6_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(DMA1_Stream6_IRQn);

	uart7_hdma_rx.Instance                 = DMA1_Stream6;
	uart7_hdma_rx.Init.Request             = DMA_REQUEST_UART7_RX;
	uart7_hdma_rx.Init.Direction           = DMA_PERIPH_TO_MEMORY;
	uart7_hdma_rx.Init.PeriphInc           = DMA_PINC_DISABLE;
	uart7_hdma_rx.Init.MemInc              = DMA_MINC_ENABLE;
	uart7_hdma_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
	uart7_hdma_rx.Init.MemDataAlignment    = DMA_MDATAALIGN_BYTE;
	uart7_hdma_rx.Init.Mode                = DMA_NORMAL;
	uart7_hdma_rx.Init.Priority            = DMA_PRIORITY_LOW;
	uart7_hdma_rx.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;

	if(HAL_DMA_Init(&uart7_hdma_rx) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}
	__HAL_LINKDMA(&uart7handle, hdmarx, uart7_hdma_rx);
}
#endif

#if OPEN_UART8 == 1
/****************************************************************************
* 名    称：gd_InitUart8DMA
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：内部配置
****************************************************************************/
static void gd_InitUart8DMA(void)
{
	__HAL_RCC_DMA1_CLK_ENABLE();

	HAL_NVIC_SetPriority(DMA1_Stream7_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(DMA1_Stream7_IRQn);

	uart8_hdma_rx.Instance                 = DMA1_Stream7;
	uart8_hdma_rx.Init.Request             = DMA_REQUEST_UART8_RX;
	uart8_hdma_rx.Init.Direction           = DMA_PERIPH_TO_MEMORY;
	uart8_hdma_rx.Init.PeriphInc           = DMA_PINC_DISABLE;
	uart8_hdma_rx.Init.MemInc              = DMA_MINC_ENABLE;
	uart8_hdma_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
	uart8_hdma_rx.Init.MemDataAlignment    = DMA_MDATAALIGN_BYTE;
	uart8_hdma_rx.Init.Mode                = DMA_NORMAL;
	uart8_hdma_rx.Init.Priority            = DMA_PRIORITY_LOW;
	uart8_hdma_rx.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;

	if(HAL_DMA_Init(&uart8_hdma_rx) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}

	__HAL_LINKDMA(&uart8handle, hdmarx, uart8_hdma_rx);
}
#endif

#if OPEN_USART1 == 1
/****************************************************************************
* 名    称：gd_InitUsart1
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：外部调用
****************************************************************************/
void gd_InitUsart1(uint32_t _usBaudRate)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

	PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_USART1;
	PeriphClkInitStruct.Usart16ClockSelection = RCC_USART16CLKSOURCE_D2PCLK2;
	if(HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	/* 使能 USARTx 时钟 */
	USART1_CLK_ENABLE();

	/* 使能 GPIO TX/RX 时钟 */
	USART1_TX_GPIO_CLK_ENABLE();
	USART1_RX_GPIO_CLK_ENABLE();

	/* 配置TX引脚 */
	GPIO_InitStruct.Pin       = USART1_TX_PIN;
	GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull      = GPIO_PULLUP;
	GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.Alternate = USART1_TX_AF;
	HAL_GPIO_Init(USART1_TX_GPIO_PORT, &GPIO_InitStruct);

	/* 配置RX引脚 */
	GPIO_InitStruct.Pin       = USART1_RX_PIN;
	GPIO_InitStruct.Alternate = USART1_RX_AF;
	HAL_GPIO_Init(USART1_RX_GPIO_PORT, &GPIO_InitStruct);

	/* 配置DMA */
	gd_InitUsart1DMA();

	/* USART1 interrupt Init */
	HAL_NVIC_SetPriority(USART1_IRQn, 0, 0); /* 子优先级-0，抢占优先级-0 */
	HAL_NVIC_EnableIRQ(USART1_IRQn);

	/* 配置波特率、奇偶校验 */
	usart1handle.Instance                    = USART1;
	usart1handle.Init.BaudRate               = _usBaudRate;
	usart1handle.Init.WordLength             = UART_WORDLENGTH_8B;
	usart1handle.Init.StopBits               = UART_STOPBITS_1;
	usart1handle.Init.Parity                 = UART_PARITY_NONE;
	usart1handle.Init.Mode                   = UART_MODE_TX_RX;
	usart1handle.Init.HwFlowCtl              = UART_HWCONTROL_NONE;
	usart1handle.Init.OverSampling           = UART_OVERSAMPLING_16;
	usart1handle.Init.OneBitSampling         = UART_ONE_BIT_SAMPLE_DISABLE;
	usart1handle.Init.ClockPrescaler         = UART_PRESCALER_DIV1;
	usart1handle.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

	if(HAL_UART_Init(&usart1handle) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_SetTxFifoThreshold(&usart1handle, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_SetRxFifoThreshold(&usart1handle, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_DisableFifoMode(&usart1handle) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	gd_UsartStart(&usart1handle, USART1TIMEOUT);
}
#endif

#if OPEN_USART2 == 1
/****************************************************************************
* 名    称：gd_InitUsart2
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：外部调用
****************************************************************************/
void gd_InitUsart2(uint32_t _usBaudRate)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

	PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_USART2;
	PeriphClkInitStruct.Usart234578ClockSelection = RCC_USART234578CLKSOURCE_D2PCLK1;
	if(HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	/* 使能 USARTx 时钟 */
	USART2_CLK_ENABLE();

	/* 使能 GPIO TX/RX 时钟 */
	USART2_TX_GPIO_CLK_ENABLE();
	USART2_RX_GPIO_CLK_ENABLE();

	/* 配置TX引脚 */
	GPIO_InitStruct.Pin       = USART2_TX_PIN;
	GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull      = GPIO_NOPULL;
	GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.Alternate = USART2_TX_AF;
	HAL_GPIO_Init(USART2_TX_GPIO_PORT, &GPIO_InitStruct);

	/* 配置RX引脚 */
	GPIO_InitStruct.Pin       = USART2_RX_PIN;
	GPIO_InitStruct.Alternate = USART2_RX_AF;
	HAL_GPIO_Init(USART2_RX_GPIO_PORT, &GPIO_InitStruct);

	/* 配置DMA */
	gd_InitUsart2DMA();

	/* USART1 interrupt Init */
	HAL_NVIC_SetPriority(USART2_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(USART2_IRQn);

	/* 配置波特率、奇偶校验 */
	usart2handle.Instance                    = USART2;
	usart2handle.Init.BaudRate               = _usBaudRate;
	usart2handle.Init.WordLength             = UART_WORDLENGTH_8B;
	usart2handle.Init.StopBits               = UART_STOPBITS_1;
	usart2handle.Init.Parity                 = UART_PARITY_NONE;
	usart2handle.Init.Mode                   = UART_MODE_TX_RX;
	usart2handle.Init.HwFlowCtl              = UART_HWCONTROL_NONE;
	usart2handle.Init.OverSampling           = UART_OVERSAMPLING_16;
	usart2handle.Init.OneBitSampling         = UART_ONE_BIT_SAMPLE_DISABLE;
	usart2handle.Init.ClockPrescaler         = UART_PRESCALER_DIV1;
	usart2handle.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

	if(HAL_UART_Init(&usart2handle) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_SetTxFifoThreshold(&usart2handle, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_SetRxFifoThreshold(&usart2handle, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_DisableFifoMode(&usart2handle) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	gd_UsartStart(&usart2handle, USART2TIMEOUT);
}
#endif

#if OPEN_USART3 == 1
/****************************************************************************
* 名    称：gd_InitUsart3
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：外部调用
****************************************************************************/
void gd_InitUsart3(uint32_t _usBaudRate)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

	PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_USART3;
	PeriphClkInitStruct.Usart234578ClockSelection = RCC_USART234578CLKSOURCE_D2PCLK1;
	if(HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	/* 使能 USARTx 时钟 */
	USART3_CLK_ENABLE();

	/* 使能 GPIO TX/RX 时钟 */
	USART3_TX_GPIO_CLK_ENABLE();
	USART3_RX_GPIO_CLK_ENABLE();

	/* 配置TX引脚 */
	GPIO_InitStruct.Pin       = USART3_TX_PIN;
	GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull      = GPIO_NOPULL;
	GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.Alternate = USART3_TX_AF;
	HAL_GPIO_Init(USART3_TX_GPIO_PORT, &GPIO_InitStruct);

	/* 配置RX引脚 */
	GPIO_InitStruct.Pin       = USART3_RX_PIN;
	GPIO_InitStruct.Alternate = USART3_RX_AF;
	HAL_GPIO_Init(USART3_RX_GPIO_PORT, &GPIO_InitStruct);

	/* 配置DMA */
	gd_InitUsart3DMA();

	HAL_NVIC_SetPriority(USART3_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(USART3_IRQn);

	/* 配置波特率、奇偶校验 */
	usart3handle.Instance                    = USART3;
	usart3handle.Init.BaudRate               = _usBaudRate;
	usart3handle.Init.WordLength             = UART_WORDLENGTH_8B;
	usart3handle.Init.StopBits               = UART_STOPBITS_1;
	usart3handle.Init.Parity                 = UART_PARITY_NONE;
	usart3handle.Init.Mode                   = UART_MODE_TX_RX;
	usart3handle.Init.HwFlowCtl              = UART_HWCONTROL_NONE;
	usart3handle.Init.OverSampling           = UART_OVERSAMPLING_16;
	usart3handle.Init.OneBitSampling         = UART_ONE_BIT_SAMPLE_DISABLE;
	usart3handle.Init.ClockPrescaler         = UART_PRESCALER_DIV1;
	usart3handle.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

	if(HAL_UART_Init(&usart3handle) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_SetTxFifoThreshold(&usart3handle, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_SetRxFifoThreshold(&usart3handle, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_DisableFifoMode(&usart3handle) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);
		
	gd_UsartStart(&usart3handle, USART3TIMEOUT);		
}
#endif

#if OPEN_UART4 == 1
/****************************************************************************
* 名    称：gd_InitUart4
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：外部调用
****************************************************************************/
void gd_InitUart4(uint32_t _usBaudRate)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

	PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_UART4;
	PeriphClkInitStruct.Usart234578ClockSelection = RCC_USART234578CLKSOURCE_D2PCLK1;
	if(HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	/* 使能 USARTx 时钟 */
	UART4_CLK_ENABLE();

	/* 使能 GPIO TX/RX 时钟 */
	UART4_TX_GPIO_CLK_ENABLE();
	UART4_RX_GPIO_CLK_ENABLE();

	/* 配置TX引脚 */
	GPIO_InitStruct.Pin       = UART4_TX_PIN;
	GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull      = GPIO_PULLUP;
	GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.Alternate = UART4_TX_AF;
	HAL_GPIO_Init(UART4_TX_GPIO_PORT, &GPIO_InitStruct);

	/* 配置RX引脚 */
	GPIO_InitStruct.Pin       = UART4_RX_PIN;
	GPIO_InitStruct.Alternate = UART4_RX_AF;
	HAL_GPIO_Init(UART4_RX_GPIO_PORT, &GPIO_InitStruct);

	/* 配置DMA */
	gd_InitUart4DMA();

	HAL_NVIC_SetPriority(UART4_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(UART4_IRQn);

	/* 配置波特率、奇偶校验 */
	uart4handle.Instance                    = UART4;
	uart4handle.Init.BaudRate               = _usBaudRate;
	uart4handle.Init.WordLength             = UART_WORDLENGTH_8B;
	uart4handle.Init.StopBits               = UART_STOPBITS_1;
	uart4handle.Init.Parity                 = UART_PARITY_NONE;
	uart4handle.Init.Mode                   = UART_MODE_TX_RX;
	uart4handle.Init.HwFlowCtl              = UART_HWCONTROL_NONE;
	uart4handle.Init.OverSampling           = UART_OVERSAMPLING_16;
	uart4handle.Init.OneBitSampling         = UART_ONE_BIT_SAMPLE_DISABLE;
	uart4handle.Init.ClockPrescaler         = UART_PRESCALER_DIV1;
	/* 用于实现引脚交换 */
	uart4handle.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_SWAP_INIT;	
	uart4handle.AdvancedInit.Swap           = UART_ADVFEATURE_SWAP_ENABLE;
  
	if(HAL_UART_Init(&uart4handle) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_SetTxFifoThreshold(&uart4handle, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_SetRxFifoThreshold(&uart4handle, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_DisableFifoMode(&uart4handle) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);
		
	gd_UsartStart(&uart4handle, UART4TIMEOUT);		
}
#endif

#if OPEN_UART5 == 1
/****************************************************************************
* 名    称：gd_InitUart5
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：外部调用
****************************************************************************/
void gd_InitUart5(uint32_t _usBaudRate)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

	PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_UART5;
	PeriphClkInitStruct.Usart234578ClockSelection = RCC_USART234578CLKSOURCE_D2PCLK1;
	if(HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	/* 使能 USARTx 时钟 */
	UART5_CLK_ENABLE();

	/* 使能 GPIO TX/RX 时钟 */
	UART5_TX_GPIO_CLK_ENABLE();
	UART5_RX_GPIO_CLK_ENABLE();

	/* 配置TX引脚 */
	GPIO_InitStruct.Pin       = UART5_TX_PIN;
	GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull      = GPIO_NOPULL;
	GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.Alternate = UART5_TX_AF;
	HAL_GPIO_Init(UART5_TX_GPIO_PORT, &GPIO_InitStruct);

	/* 配置RX引脚 */
	GPIO_InitStruct.Pin       = UART5_RX_PIN;
	GPIO_InitStruct.Alternate = UART5_RX_AF;
	HAL_GPIO_Init(UART5_RX_GPIO_PORT, &GPIO_InitStruct);

	/* 配置DMA */
	gd_InitUart5DMA();

	HAL_NVIC_SetPriority(UART5_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(UART5_IRQn);

	/* 配置波特率、奇偶校验 */
	uart5handle.Instance                    = UART5;
	uart5handle.Init.BaudRate               = _usBaudRate;
	uart5handle.Init.WordLength             = UART_WORDLENGTH_8B;
	uart5handle.Init.StopBits               = UART_STOPBITS_1;
	uart5handle.Init.Parity                 = UART_PARITY_NONE;
	uart5handle.Init.Mode                   = UART_MODE_TX_RX;
	uart5handle.Init.HwFlowCtl              = UART_HWCONTROL_NONE;
	uart5handle.Init.OverSampling           = UART_OVERSAMPLING_16;
	uart5handle.Init.OneBitSampling         = UART_ONE_BIT_SAMPLE_DISABLE;
	uart5handle.Init.ClockPrescaler         = UART_PRESCALER_DIV1;
	uart5handle.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

	if(HAL_UART_Init(&uart5handle) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_SetTxFifoThreshold(&uart5handle, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_SetRxFifoThreshold(&uart5handle, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_DisableFifoMode(&uart5handle) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);
		
	gd_UsartStart(&uart5handle, UART5TIMEOUT);			
}
#endif

#if OPEN_USART6 == 1
/****************************************************************************
* 名    称：gd_InitUsart6
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：外部调用
****************************************************************************/
void gd_InitUsart6(uint32_t _usBaudRate)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

	PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_USART6;
	PeriphClkInitStruct.Usart16ClockSelection = RCC_USART16CLKSOURCE_D2PCLK2;
	if(HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	/* 使能 USARTx 时钟 */
	USART6_CLK_ENABLE();

	/* 使能 GPIO TX/RX 时钟 */
	USART6_TX_GPIO_CLK_ENABLE();
	USART6_RX_GPIO_CLK_ENABLE();

	/* 配置TX引脚 */
	GPIO_InitStruct.Pin       = USART6_TX_PIN;
	GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull      = GPIO_NOPULL;
	GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.Alternate = USART6_TX_AF;
	HAL_GPIO_Init(USART6_TX_GPIO_PORT, &GPIO_InitStruct);

	/* 配置RX引脚 */
	GPIO_InitStruct.Pin       = USART6_RX_PIN;
	GPIO_InitStruct.Alternate = USART6_RX_AF;
	HAL_GPIO_Init(USART6_RX_GPIO_PORT, &GPIO_InitStruct);

	/* 配置DMA */
	gd_InitUsart6DMA();

	HAL_NVIC_SetPriority(USART6_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(USART6_IRQn);

	/* 配置波特率、奇偶校验 */
	usart6handle.Instance                    = USART6;
	usart6handle.Init.BaudRate               = _usBaudRate;
	usart6handle.Init.WordLength             = UART_WORDLENGTH_8B;
	usart6handle.Init.StopBits               = UART_STOPBITS_1;
	usart6handle.Init.Parity                 = UART_PARITY_NONE;
	usart6handle.Init.Mode                   = UART_MODE_TX_RX;
	usart6handle.Init.HwFlowCtl              = UART_HWCONTROL_NONE;
	usart6handle.Init.OverSampling           = UART_OVERSAMPLING_16;
	usart6handle.Init.OneBitSampling         = UART_ONE_BIT_SAMPLE_DISABLE;
	usart6handle.Init.ClockPrescaler         = UART_PRESCALER_DIV1;
	usart6handle.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

	if(HAL_UART_Init(&usart6handle) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_SetTxFifoThreshold(&usart6handle, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_SetRxFifoThreshold(&usart6handle, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_DisableFifoMode(&usart6handle) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);
		
	gd_UsartStart(&usart6handle, USART6TIMEOUT);			
}
#endif

#if OPEN_UART7 == 1
/****************************************************************************
* 名    称：gd_InitUart7
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：外部调用
****************************************************************************/
void gd_InitUart7(uint32_t _usBaudRate)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

	PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_UART7;
	PeriphClkInitStruct.Usart234578ClockSelection = RCC_USART234578CLKSOURCE_D2PCLK1;
	if(HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	/* 使能 USARTx 时钟 */
	UART7_CLK_ENABLE();

	/* 使能 GPIO TX/RX 时钟 */
	UART7_TX_GPIO_CLK_ENABLE();
	UART7_RX_GPIO_CLK_ENABLE();

	/* 配置TX引脚 */
	GPIO_InitStruct.Pin       = UART7_TX_PIN;
	GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull      = GPIO_NOPULL;
	GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.Alternate = UART7_TX_AF;
	HAL_GPIO_Init(UART7_TX_GPIO_PORT, &GPIO_InitStruct);

	/* 配置RX引脚 */
	GPIO_InitStruct.Pin       = UART7_RX_PIN;
	GPIO_InitStruct.Alternate = UART7_RX_AF;
	HAL_GPIO_Init(UART7_RX_GPIO_PORT, &GPIO_InitStruct);

	/* 配置DMA */
	gd_InitUart7DMA();

	HAL_NVIC_SetPriority(UART7_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(UART7_IRQn);

	/* 配置波特率、奇偶校验 */
	uart7handle.Instance                    = UART7;
	uart7handle.Init.BaudRate               = _usBaudRate;
	uart7handle.Init.WordLength             = UART_WORDLENGTH_8B;
	uart7handle.Init.StopBits               = UART_STOPBITS_1;
	uart7handle.Init.Parity                 = UART_PARITY_NONE;
	uart7handle.Init.Mode                   = UART_MODE_TX_RX;
	uart7handle.Init.HwFlowCtl              = UART_HWCONTROL_NONE;
	uart7handle.Init.OverSampling           = UART_OVERSAMPLING_16;
	uart7handle.Init.OneBitSampling         = UART_ONE_BIT_SAMPLE_DISABLE;
	uart7handle.Init.ClockPrescaler         = UART_PRESCALER_DIV1;
	uart7handle.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

	if(HAL_UART_Init(&uart7handle) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_SetTxFifoThreshold(&uart7handle, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_SetRxFifoThreshold(&uart7handle, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_DisableFifoMode(&uart7handle) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);
		
	gd_UsartStart(&uart7handle, UART7TIMEOUT);			
}
#endif

#if OPEN_UART8 == 1
/****************************************************************************
* 名    称：gd_uart8_config
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：外部调用
****************************************************************************/
void gd_InitUart8(uint32_t _usBaudRate)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

	PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_UART8;
	PeriphClkInitStruct.Usart234578ClockSelection = RCC_USART234578CLKSOURCE_D2PCLK1;
	if(HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	/* 使能 USARTx 时钟 */
	UART8_CLK_ENABLE();

	/* 使能 GPIO TX/RX 时钟 */
	UART8_TX_GPIO_CLK_ENABLE();
	UART8_RX_GPIO_CLK_ENABLE();

	/* 配置TX引脚 */
	GPIO_InitStruct.Pin       = UART8_TX_PIN;
	GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull      = GPIO_NOPULL;
	GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.Alternate = UART8_TX_AF;
	HAL_GPIO_Init(UART8_TX_GPIO_PORT, &GPIO_InitStruct);

	/* 配置RX引脚 */
	GPIO_InitStruct.Pin       = UART8_RX_PIN;
	GPIO_InitStruct.Alternate = UART8_RX_AF;
	HAL_GPIO_Init(UART8_RX_GPIO_PORT, &GPIO_InitStruct);

	/* 配置DMA */
	gd_InitUart8DMA();

	HAL_NVIC_SetPriority(UART8_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(UART8_IRQn);

	/* 配置波特率、奇偶校验 */
	uart8handle.Instance                    = UART8;
	uart8handle.Init.BaudRate               = _usBaudRate;
	uart8handle.Init.WordLength             = UART_WORDLENGTH_8B;
	uart8handle.Init.StopBits               = UART_STOPBITS_1;
	uart8handle.Init.Parity                 = UART_PARITY_NONE;
	uart8handle.Init.Mode                   = UART_MODE_TX_RX;
	uart8handle.Init.HwFlowCtl              = UART_HWCONTROL_NONE;
	uart8handle.Init.OverSampling           = UART_OVERSAMPLING_16;
	uart8handle.Init.OneBitSampling         = UART_ONE_BIT_SAMPLE_DISABLE;
	uart8handle.Init.ClockPrescaler         = UART_PRESCALER_DIV1;
	/* 用于实现引脚交换 */
	uart8handle.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_SWAP_INIT;
	uart8handle.AdvancedInit.Swap           = UART_ADVFEATURE_SWAP_ENABLE;
	
	if(HAL_UART_Init(&uart8handle) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_SetTxFifoThreshold(&uart8handle, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_SetRxFifoThreshold(&uart8handle, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);

	if(HAL_UARTEx_DisableFifoMode(&uart8handle) != HAL_OK)
		Error_Handler(__FILE__, __LINE__);
		
	gd_UsartStart(&uart8handle, UART8TIMEOUT);			
}
#endif

/*
****************************************************************************
* 函 数 名：HAL_UART_MspDeInit
* 功能说明：无
* 形    参：无
* 返 回 值：无
****************************************************************************
*/
void HAL_UART_MspDeInit(UART_HandleTypeDef* huart)
{
#if OPEN_USART1
	if(huart->Instance == USART1)
	{
		/* Peripheral clock disable */
		__HAL_RCC_USART1_CLK_DISABLE();

		/* USART1 GPIO Configuration */
		HAL_GPIO_DeInit(USART1_TX_GPIO_PORT, USART1_TX_PIN);
		HAL_GPIO_DeInit(USART1_RX_GPIO_PORT, USART1_RX_PIN);

		/* USART1 DMA DeInit */
		HAL_DMA_DeInit(huart->hdmarx);

		/* USART1 interrupt Deinit */
		HAL_NVIC_DisableIRQ(USART1_IRQn);
	}
#endif
#if OPEN_USART2
	else if(huart->Instance == USART2)
	{
		__HAL_RCC_USART2_CLK_DISABLE();

		HAL_GPIO_DeInit(USART2_TX_GPIO_PORT, USART2_TX_PIN);
		HAL_GPIO_DeInit(USART2_RX_GPIO_PORT, USART2_RX_PIN);

		HAL_DMA_DeInit(huart->hdmarx);

		HAL_NVIC_DisableIRQ(USART2_IRQn);
	}
#endif
#if OPEN_USART3
	else if(huart->Instance == USART3)
	{
		__HAL_RCC_USART3_CLK_DISABLE();

		HAL_GPIO_DeInit(USART3_TX_GPIO_PORT, USART3_TX_PIN);
		HAL_GPIO_DeInit(USART3_RX_GPIO_PORT, USART3_RX_PIN);

		HAL_DMA_DeInit(huart->hdmarx);

		HAL_NVIC_DisableIRQ(USART3_IRQn);
	}
#endif
#if OPEN_UART4 == 1
	else if(huart->Instance == UART4)
	{
		__HAL_RCC_UART4_CLK_DISABLE();

		HAL_GPIO_DeInit(UART4_TX_GPIO_PORT, UART4_TX_PIN);
		HAL_GPIO_DeInit(UART4_RX_GPIO_PORT, UART4_RX_PIN);

		HAL_DMA_DeInit(huart->hdmarx);

		HAL_NVIC_DisableIRQ(UART4_IRQn);
	}
#endif
#if OPEN_UART5 == 1
	else if(huart->Instance == UART5)
	{
		__HAL_RCC_UART5_CLK_DISABLE();

		HAL_GPIO_DeInit(UART5_TX_GPIO_PORT, UART5_TX_PIN);
		HAL_GPIO_DeInit(UART5_RX_GPIO_PORT, UART5_RX_PIN);

		HAL_DMA_DeInit(huart->hdmarx);

		HAL_NVIC_DisableIRQ(UART5_IRQn);
	}
#endif
#if OPEN_USART6 == 1
	else if(huart->Instance == USART6)
	{
		__HAL_RCC_USART6_CLK_DISABLE();

		HAL_GPIO_DeInit(USART6_TX_GPIO_PORT, USART6_TX_PIN);
		HAL_GPIO_DeInit(USART6_RX_GPIO_PORT, USART6_RX_PIN);

		HAL_DMA_DeInit(huart->hdmarx);

		HAL_NVIC_DisableIRQ(USART6_IRQn);
	}
#endif
#if OPEN_UART7 == 1
	else if(huart->Instance == UART7)
	{
		__HAL_RCC_UART7_CLK_DISABLE();

		HAL_GPIO_DeInit(UART7_TX_GPIO_PORT, UART7_TX_PIN);
		HAL_GPIO_DeInit(UART7_RX_GPIO_PORT, UART7_RX_PIN);

		HAL_DMA_DeInit(huart->hdmarx);

		HAL_NVIC_DisableIRQ(UART7_IRQn);
	}
#endif
#if OPEN_UART8 == 1
	else if(huart->Instance == UART8)
	{
		__HAL_RCC_UART8_CLK_DISABLE();

		HAL_GPIO_DeInit(UART8_TX_GPIO_PORT, UART8_TX_PIN);
		HAL_GPIO_DeInit(UART8_RX_GPIO_PORT, UART8_RX_PIN);

		HAL_DMA_DeInit(huart->hdmarx);

		HAL_NVIC_DisableIRQ(UART8_IRQn);
	}
#endif
}

#if OPEN_USART1 == 1
void DMA1_Stream0_IRQHandler(void)
{
	HAL_DMA_IRQHandler(&usart1_hdma_rx);
}

/****************************************************************************
* 名    称：USART1_IRQHandler
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：内部配置
****************************************************************************/
void USART1_IRQHandler(void)
{
	gd_UsartRecvTimeout(&usart1handle);
	HAL_UART_IRQHandler(&usart1handle);
}
#endif

#if OPEN_USART2 == 1
void DMA1_Stream1_IRQHandler(void)
{
	HAL_DMA_IRQHandler(&usart2_hdma_rx);
}

/****************************************************************************
* 名    称：USART2_IRQHandler
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：内部配置
****************************************************************************/
void USART2_IRQHandler(void)
{
	gd_UsartRecvTimeout(&usart2handle);
	HAL_UART_IRQHandler(&usart2handle);
}
#endif

#if OPEN_USART3 == 1
void DMA1_Stream2_IRQHandler(void)
{
	HAL_DMA_IRQHandler(&usart3_hdma_rx);
}

/****************************************************************************
* 名    称：USART3_IRQHandler
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：内部配置
****************************************************************************/
void USART3_IRQHandler(void)
{
	gd_UsartRecvTimeout(&usart3handle);
	HAL_UART_IRQHandler(&usart3handle);
}
#endif

#if OPEN_UART4 == 1
void DMA1_Stream3_IRQHandler(void)
{
	HAL_DMA_IRQHandler(&uart4_hdma_rx);
}

/****t***********************************************************************
* 名    称：UART4_IRQHandler
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：内部配置
****************************************************************************/
void UART4_IRQHandler(void)
{
	gd_UsartRecvTimeout(&uart4handle);
	HAL_UART_IRQHandler(&uart4handle);
}
#endif

#if OPEN_UART5 == 1
void DMA1_Stream4_IRQHandler(void)
{
	HAL_DMA_IRQHandler(&uart5_hdma_rx);
}
/***
*************************************************************************
* 名    称：UART5_IRQHandler
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：内部配置
****************************************************************************/
void UART5_IRQHandler(void)
{
	gd_UsartRecvTimeout(&uart5handle);
	HAL_UART_IRQHandler(&uart5handle);
}
#endif

#if OPEN_USART6 == 1
void DMA1_Stream5_IRQHandler(void)
{
	HAL_DMA_IRQHandler(&usart6_hdma_rx);
}
/****************************************************************************
* 名    称：USART6_IRQHandler
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：内部配置
****************************************************************************/
void USART6_IRQHandler(void)
{
	gd_UsartRecvTimeout(&usart6handle);
	HAL_UART_IRQHandler(&usart6handle);
}
#endif

#if OPEN_UART7 == 1
void DMA1_Stream6_IRQHandler(void)
{
	HAL_DMA_IRQHandler(&uart7_hdma_rx);
}

/****************************************************************************
* 名    称：UART7_IRQHandler
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：内部配置
****************************************************************************/
void UART7_IRQHandler(void)
{
	gd_UsartRecvTimeout(&uart7handle);
	HAL_UART_IRQHandler(&uart7handle);
}
#endif

#if OPEN_UART8 == 1
void DMA1_Stream7_IRQHandler(void)
{
	HAL_DMA_IRQHandler(&uart8_hdma_rx);
}

/****************************************************************************
* 名    称：UART8_IRQHandler
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：内部配置
****************************************************************************/
void UART8_IRQHandler(void)
{
	gd_UsartRecvTimeout(&uart8handle);
	HAL_UART_IRQHandler(&uart8handle);
}
#endif

/*
****************************************************************************
* 函 数 名：HAL_UART_ErrorCallback
* 功能说明：无
* 形    参：无
* 返 回 值：无
****************************************************************************
*/
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
#if OPEN_USART1 == 1
	if(huart->Instance == USART1)
	{
		log_error("%s --> Usart1 ErrorCallback(0x%X).", __func__, huart->ErrorCode);
		
		HAL_UART_DeInit(huart);
		gd_InitUsart1(USART1_BAUDRATE);
	}
#endif
#if OPEN_USART2 == 1
	else if(huart->Instance == USART2)
	{
		log_error("%s --> Usart2 ErrorCallback(0x%X).", __func__, huart->ErrorCode);
	
		HAL_UART_DeInit(huart);
		gd_InitUsart3(USART2_BAUDRATE);	
	}
#endif
#if OPEN_USART3 == 1
	else if(huart->Instance == USART3)
	{
		log_error("%s --> Usart3 ErrorCallback(0x%X).", __func__, huart->ErrorCode);
		
		HAL_UART_DeInit(huart);
		gd_InitUsart3(USART3_BAUDRATE);
	}
#endif
#if OPEN_UART4 == 1
	else if(huart->Instance == UART4)
	{
		log_error("%s --> Uart4 ErrorCallback(0x%X).", __func__, huart->ErrorCode);
		
		HAL_UART_DeInit(huart);
		gd_InitUart4(UART4_BAUDRATE);
	}
#endif
#if OPEN_UART5 == 1
	else if(huart->Instance == UART5)
	{
		log_error("%s --> Uart5 ErrorCallback(0x%X).", __func__, huart->ErrorCode);
		
		HAL_UART_DeInit(huart);
		gd_InitUart5(UART5_BAUDRATE);		
	}
#endif
#if OPEN_USART6 == 1
	else if(huart->Instance == USART6)
	{
		log_error("%s --> Usart6 ErrorCallback(0x%X).", __func__, huart->ErrorCode);
	
		HAL_UART_DeInit(huart);
		gd_InitUsart6(USART6_BAUDRATE);	
	}
#endif
#if OPEN_UART7 == 1
	else if(huart->Instance == UART7)
	{
		log_error("%s --> Uart7 ErrorCallback(0x%X).", __func__, huart->ErrorCode);
		
		HAL_UART_DeInit(huart);
		gd_InitUart7(UART7_BAUDRATE);			
	}
#endif
#if OPEN_UART8 == 1
	else if(huart->Instance == UART8)
	{
		log_error("%s --> Uart8 ErrorCallback(0x%X).", __func__, huart->ErrorCode);
		
		HAL_UART_DeInit(huart);
		gd_InitUart8(UART8_BAUDRATE);		
	}
#endif
}

int fputc(int ch, FILE *f)
{
	/* 发送一个字节数据到串口 */
	HAL_UART_Transmit(&Printhandle, (uint8_t *)&ch, 1, 1000);

	return (ch);
}

/*****************  发送字符串 **********************/
// 例子 gd_usart_send_string((uint8_t *)" usart5 → vTask_task1：我又走了 1 秒钟\r\n");
void gd_usart_send_string(UART_HandleTypeDef usartxHandle, uint8_t *str)
{
	unsigned int k = 0;
	do
	{
		HAL_UART_Transmit(&usartxHandle, (uint8_t *)(str + k), 1, 1000);
		k++;
	}
	while(*(str + k) != '\0');
}

void gd_usartx_send(UART_HandleTypeDef usartxHandle, uint8_t *sendbuffer, uint16_t sendlength)
{
	HAL_UART_Transmit(&usartxHandle, sendbuffer, sendlength, 1000);
}

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
