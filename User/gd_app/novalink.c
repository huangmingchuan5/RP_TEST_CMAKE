#include "includes.h"
#include "novalink.h"

uint8_t WorkMode_Set = 1;
uint16_t ad7768Set = 0;	
static char GetwaySet_buf[50] = {0};
uint8_t	ad7768Set_Buf[64];
uint8_t ad7768filter = 0;
uint8_t ad7768sps = 0;	
/* 定协议返回信息结构体 */
struct InfoBack_Buf InfoBack_buf = 
{
	.CRCErr_InfoBack    = {0x47,0x44,0x0e,0x01,0x01,0x48,0x45},
	.PackQHErr_InfoBack = {0x47,0x44,0x0f,0x01,0x01,0x48,0x45},
	.FucErr_InfoBack    = {0x47,0x44,0x10,0x01,0x01,0x48,0x45},
	.NumErr_InfoBack    = {0x47,0x44,0x11,0x01,0x01,0x48,0x45}
};

/*
*********************************************************************************************************
*	函 数 名: MODH_SendAckWithCRC
*	功能说明: 发送应答,自动加CRC.  
*	形    参: 无。
*	返 回 值: 无
*********************************************************************************************************
*/
static void NovaLink_SendAckWithCRC(uint8_t *_buf, uint16_t _len)
{
	uint16_t crc;
	int8_t ret = 0;	
	crc = gd_CRC16_Modbus(_buf, _len);
	_buf[_len++] = crc >> 8;
	_buf[_len++] = crc;	
	ret = gd_EthSendData(&gd_TCPSocketDebug, _buf, _len);
	if (ret != 0)
	{
		log_info("%s --> gd_EthSendData Error(%d).", __func__, ret);
	}	
}

/* NovaLink通信协议解析函数,采集模式下使用 */
void NovaLink_ETH_Sampling(uint8_t *_ucData, uint32_t _ulBytes)
{
	uint8_t Agreement_Mode = 0;
	uint8_t crc16 = 0;
	uint8_t ret_nx = 0;
	ULONG actual_events = 0;
	UINT status = 0;	
	__IO uint32_t ulBytes = 0;

	ulBytes = _ulBytes;
	
	if(_ucData[1] != 0)
	{		
		_Hex_DEBUG_ARRAY(&_ucData[1], ulBytes);
		/* 计算CRC校验和，这里是将接收到的数据包含CRC16值一起做CRC16，结果是0，表示正确接收 */
		crc16 = gd_CRC16_Modbus(&_ucData[1], ulBytes);
		if (crc16 != 0)
		{
			/* 发送接收数据CRC校验错误反馈信息 */
			NovaLink_SendAckWithCRC(InfoBack_buf.CRCErr_InfoBack, 7);
			goto err_ret;
		}
		else
		{
//			ret = gd_EthSendData(&gd_TCPSocketDebug, "接收数据CRC校验正确...\r\n", 26);
//			if (ret != 0)
//			{
//				App_Printf("%s --> gd_EthSendData Error(%d).", __func__, ret);
//			}			
			Agreement_Mode = 1;
		}
		/* 检验包头包尾的高低位是否正确 */
		if(Agreement_Mode == 1)
		{			
			if(_ucData[1] == BAOTOU_H && _ucData[2] == BAOTOU_L && _ucData[ulBytes - 3] == BAOWEI_H && _ucData[ulBytes - 2] == BAOWEI_L)
			{
				Agreement_Mode = 2;
			}
			else 
			{
				/* 发送接收数据包头包尾校验错误反馈信息 */
				NovaLink_SendAckWithCRC(InfoBack_buf.PackQHErr_InfoBack, 7);						
				goto err_ret;	
			}							
		}
		/* 查验功能码 */
		if(Agreement_Mode == 2)
		{
			//Agreement_Mode = 3;
			switch(_ucData[3])
			{	
				case FUC_WorkMode:	
					switch(_ucData[5])
					{

						/* 查验工作模式编号码 */	
						case FUC_WorkModeSet:
							WorkMode_Set = 1;
							/* 发送AD7768数据结束 */
							status = tx_event_flags_get(&AD7768REV_EventGroup,     	  /* 事件标志控制块 */
																0x1,     																/* 等待标志 */
																TX_OR_CLEAR,   	    										/* 等待任意bit满足即可 */
																&actual_events,  	  										/* 获取实际值 */
																TX_WAIT_FOREVER);	  										/* 永久等待 */
							if(status == TX_SUCCESS)
							{		
								if((actual_events & 0x1) == 0x1)	//判断各个任务是否执行
								{		
									/* 关闭外部中断2，触发fmc数据读取 */
									HAL_NVIC_DisableIRQ(SampleTrg_INT_EXTI_IRQ);
									/* AD7768低功耗模式 */
									AD7768_StopMode();
									/* 终止AD7768采集数据发送应用任务 */
									ret_nx =  tx_thread_terminate(&AppTaskFSMCTCB);
									log_info("%s --> 1 0x%.2X   ulSendNum1=%d ulSendNum0=%d.\r\n", __func__, ret_nx, ulSendNum1, ulSendNum0);
									ulSendNum0 = 0;
									ulSendNum1 = 0;
								}
							}		
							_ucData[4] = 0XFF;												
							NovaLink_SendAckWithCRC(&_ucData[1], 7);
						break;							
						default:
							/* 发送接收数据编号码校验错误反馈信息 */
							NovaLink_SendAckWithCRC(InfoBack_buf.NumErr_InfoBack, 7);	
						break;	
					}
				break;						
				default:
				/* 发送接收数据功能码校验错误反馈信息 */
				NovaLink_SendAckWithCRC(InfoBack_buf.FucErr_InfoBack, 7);	
				break;			
			}
		}
	}
	err_ret:
	Agreement_Mode = 0;

}

/* NovaLink通信协议解析函数,网关设置模式下使用 */
void NovaLink_GetwaySet(uint8_t *_ucData, uint32_t _ulBytes)
{
	uint8_t Agreement_Mode = 0;
	uint8_t crc16 = 0;	
	__IO uint32_t ulBytes = 0;

	ulBytes = _ulBytes;
	
	if(_ucData[1] != 0)
	{		
		_Hex_DEBUG_ARRAY(&_ucData[1], _ulBytes);
		/* 计算CRC校验和，这里是将接收到的数据包含CRC16值一起做CRC16，结果是0，表示正确接收 */
		crc16 = gd_CRC16_Modbus(&_ucData[1], ulBytes);
		if (crc16 != 0)
		{
			/* 发送接收数据CRC校验错误反馈信息 */
			NovaLink_SendAckWithCRC(InfoBack_buf.CRCErr_InfoBack, 7);
			goto err_ret;
		}
		else
		{
//			ret = gd_EthSendData(&gd_TCPSocketDebug, "接收数据CRC校验正确...\r\n", );
//			if (ret != 0)
//			{
//				App_Printf("%s --> gd_EthSendData Error(%d).", __func__, ret);
//			}			
			Agreement_Mode = 1;
		}
		/* 检验包头包尾的高低位是否正确 */
		if(Agreement_Mode == 1)
		{			
			if(_ucData[1] == BAOTOU_H && _ucData[2] == BAOTOU_L && _ucData[ulBytes - 3] == BAOWEI_H && _ucData[ulBytes - 2] == BAOWEI_L)
			{
				Agreement_Mode = 2;
			}
			else 
			{
				/* 发送接收数据包头包尾校验错误反馈信息 */
				NovaLink_SendAckWithCRC(InfoBack_buf.PackQHErr_InfoBack, 7);	
				goto err_ret;	
			}							
		}
//		
//		/* 查验功能码 */
//		if(Agreement_Mode == 2)
//		{
//			switch(_ucData[3])
//			{	
//				case FUC_GetwayMACSet:	
//					/************************* MAC地址指令输入 **************************/
////					printf("bytes_read = %d\r\n", (uint32_t)bytes_read);
//					/* 查验MAC地址指令输入格式是否正确 */
//					while((_ucData[4] != FUC_GetwayMACSet_6) || (ulBytes != 14))
//					{							
//						/* MAC地址输入格式错误,请重新输入MAC地址指令 */
//						_ucData[4] = 0X0;												
//						NovaLink_SendAckWithCRC(&_ucData[1], 12);					
////						GetwaySet_tcp_receive(&gd_TCPSocketDebug);
////						printf("bytes_read = %d\r\n", (uint32_t)bytes_read);
//						tx_thread_sleep(50);
//					}	
//					
//					memset(GetwaySet_buf, '\0', sizeof(GetwaySet_buf));
//					hex_array_to_string(&_ucData[5],GetwaySet_buf);					
//					printf("MAC地址 = %s \r\n", GetwaySet_buf);	
////					char *result = modify_csv_string((char *)Read_Ethernet_Buffer,2,3,GetwaySet_buf);				
////					str_cpy((char *)Read_Ethernet_Buffer,result);
//					// 及时释放，防止堆栈溢出，释放完置为 NULL，改成空指针，避免野指针
////					if (result != NULL) 
////					{
////							free(result);
////							result = NULL; 
////					}								
//					/* MAC设置完成 */
//					_ucData[4] = 0XFF;												
//					NovaLink_SendAckWithCRC(&_ucData[1], 12);	
//					
//					/************************* 本地IP指令输入 *************************/										
////					GetwaySet_tcp_receive(&gd_TCPSocketDebug);
//					/* 查验本地IP设置格式是否正确 */
//					while((_ucData[3] != 6) || (_ucData[4] != 4) || (ulBytes != 12))
//					{					
//						/* 本地IP地址输入格式错误,请重新输入本地IP指令 */
//						_ucData[4] = 0X0;												
//						NovaLink_SendAckWithCRC(&_ucData[1], 10);		
////						GetwaySet_tcp_receive(&gd_TCPSocketDebug);
//						tx_thread_sleep(50);
//					}	
//								
////					memset(GetwaySet_buf, '\0', sizeof(GetwaySet_buf));
////					dec_array_to_string(&_ucData[5], GetwaySet_buf);				
////					printf("本地IP = %s \r\n", GetwaySet_buf);
////					char *result1 = modify_csv_string((char *)Read_Ethernet_Buffer,3,3,GetwaySet_buf);	
////					str_cpy((char *)Read_Ethernet_Buffer,result1);
////					// 及时释放，防止堆栈溢出，释放完置为 NULL
////					if (result1 != NULL) 
////					{
////							free(result1);
////							result1 = NULL; 
////					}
//					
//					/* 本地IP地址设置完成 */
//					_ucData[4] = 0Xff;												
//					NovaLink_SendAckWithCRC(&_ucData[1], 10);		

//					/************************* 本地本地默认网关IP指令输入 *************************/								
////					GetwaySet_tcp_receive(&gd_TCPSocketDebug);
////					/* 查验本地默认网关IP设置格式是否正确 */
////					while((_ucData[3] != 7) || (_ucData[4] != 4) || (ulBytes != 12))
////					{					
////						/* 本地默认网关IP地址设置失败 */
////						_ucData[4] = 0X00;												
////						NovaLink_SendAckWithCRC(&_ucData[1], 10);	
////						GetwaySet_tcp_receive(&gd_TCPSocketDebug);
////						tx_thread_sleep(50);
////					}
//													
////					memset(GetwaySet_buf, '\0', sizeof(GetwaySet_buf));
////					dec_array_to_string(&_ucData[5], GetwaySet_buf);				
////					printf("本地默认网关IP = %s \r\n", GetwaySet_buf);
////					char *result2 = modify_csv_string((char *)Read_Ethernet_Buffer,5,3,GetwaySet_buf);	
////					str_cpy((char *)Read_Ethernet_Buffer,result2);
////					// 及时释放，防止堆栈溢出，释放完置为 NULL
////					if (result2 != NULL) 
////					{
////							free(result2);
////							result2 = NULL; 
////					}
//					
//					/* 本地默认网关IP地址设置完成 */
//					_ucData[4] = 0Xff;												
//					NovaLink_SendAckWithCRC(&_ucData[1], 10);					

//					/************************* 本地端口号指令输入 *************************/								
////					GetwaySet_tcp_receive(&gd_TCPSocketDebug);
////					/* 查验本地端口号设置格式是否正确 */
////					while((_ucData[3] != 12) || (_ucData[4] != 4) || (ulBytes != 12))
////					{					
////						/* 本地端口号设置失败 */
////						_ucData[4] = 0X00;												
////						NovaLink_SendAckWithCRC(&_ucData[1], 10);		
////						GetwaySet_tcp_receive(&gd_TCPSocketDebug);
////						tx_thread_sleep(50);
////					}
//							
////					memset(GetwaySet_buf, '\0', sizeof(GetwaySet_buf));
////					hex4_to_dec_string(&_ucData[5],GetwaySet_buf);				
////					printf("本地端口号 = %s \r\n", GetwaySet_buf);
////					char *result3 = modify_csv_string((char *)Read_Ethernet_Buffer,6,3,GetwaySet_buf);
////					str_cpy((char *)Read_Ethernet_Buffer,result3);
////					// 及时释放，防止堆栈溢出，释放完置为 NULL，改成空指针，避免野指针
////					if (result3 != NULL) 
////					{
////							free(result3);
////							result3 = NULL; 
////					}
//					
//					/* 本地端口号设置完成 */
//					_ucData[4] = 0Xff;												
//					NovaLink_SendAckWithCRC(&_ucData[1], 10);	
//					
//					/************************* 修改eeprom里的Ethernet.csv内容 *************************/
////					printf("%s\r\n", Read_Ethernet_Buffer);	
////					I2C_EE_BufferWrite(Read_Ethernet_Buffer, Ethernet_adr, sizeof(Read_Ethernet_Buffer));	
////				
////					/************************* 远程实时传输服务器IP地址指令输入 *************************/									
////					GetwaySet_tcp_receive(&gd_TCPSocketDebug);
////					/* 查验远程实时传输服务器IP设置格式是否正确 */
////					while((_ucData[3] != 8) || (_ucData[4] != 4) || (ulBytes != 12))
////					{					
////						/* 远程实时传输服务器IP设置失败 */
////						_ucData[4] = 0X00;												
////						NovaLink_SendAckWithCRC(&_ucData[1], 10);	
////						GetwaySet_tcp_receive(&gd_TCPSocketDebug);
////						tx_thread_sleep(50);
////					}
////							
////					memset(GetwaySet_buf, '\0', sizeof(GetwaySet_buf));
////					dec_array_to_string(&_ucData[5], GetwaySet_buf);				
////					printf("远程实时传输服务器IP = %s \r\n", GetwaySet_buf);
////					char *result4 = modify_csv_string((char *)Read_Device_Buffer,4,3,GetwaySet_buf);	
////					str_cpy((char *)Read_Device_Buffer,result4);
////					// 及时释放，防止堆栈溢出，释放完置为 NULL
////					if (result4 != NULL) 
////					{
////							free(result4);
////							result4 = NULL; 
////					}
//					
////					/* 远程实时传输服务器IP设置完成 */
////					_ucData[4] = 0Xff;												
////					NovaLink_SendAckWithCRC(&_ucData[1], 10);													
////					
////					/************************* 远程实时传输服务器端口号指令输入 *************************/								
////					GetwaySet_tcp_receive(&gd_TCPSocketDebug);
////					/* 查验远程实时传输服务器端口号格式是否正确 */
////					while((_ucData[3] != 9) || (_ucData[4] != 4) || (ulBytes != 12))
////					{					
////						/* 远程实时传输服务器端口号设置失败 */
////						_ucData[4] = 0X00;												
////						NovaLink_SendAckWithCRC(&_ucData[1], 10);		
////						GetwaySet_tcp_receive(&gd_TCPSocketDebug);
////						tx_thread_sleep(50);
////					}
////							
////					memset(GetwaySet_buf, '\0', sizeof(GetwaySet_buf));
////					hex4_to_dec_string(&_ucData[5],GetwaySet_buf);
////					printf("远程实时传输服务器端口号 = %s \r\n", GetwaySet_buf);
////					char *result5 = modify_csv_string((char *)Read_Device_Buffer,5,3,GetwaySet_buf);
////					str_cpy((char *)Read_Device_Buffer,result5);
////					// 及时释放，防止堆栈溢出，释放完置为 NULL
////					if (result5 != NULL) 
////					{
////							free(result5);
////							result5 = NULL; 
////					}	
////					
////					/* 远程实时传输服务器端口号设置完成 */
////					_ucData[4] = 0Xff;												
////					NovaLink_SendAckWithCRC(&_ucData[1], 10);	

////					/************************* 远程指令收发服务器IP地址指令输入 *************************/								
////					GetwaySet_tcp_receive(&gd_TCPSocketDebug);
////					/* 查验远程指令收发服务器IP设置格式是否正确 */
////					while((_ucData[3] != 10) || (_ucData[4] != 4) || (ulBytes != 12))
////					{					
////						/* 远程指令收发服务器IP设置失败 */
////						_ucData[4] = 0X00;												
////						NovaLink_SendAckWithCRC(&_ucData[1], 10);	
////						GetwaySet_tcp_receive(&gd_TCPSocketDebug);
////						tx_thread_sleep(50);
////					}
////							
////					memset(GetwaySet_buf, '\0', sizeof(GetwaySet_buf));
////					dec_array_to_string(&_ucData[5], GetwaySet_buf);				
////					printf("远程指令收发服务器IP = %s \r\n", GetwaySet_buf);
////					char *result6 =	modify_csv_string((char *)Read_Device_Buffer,4,3,GetwaySet_buf);				
////					str_cpy((char *)Read_Device_Buffer,result6);
////					// 及时释放，防止堆栈溢出，释放完置为 NULL
////					if (result6 != NULL) 
////					{
////							free(result6);
////							result6 = NULL; 
////					}					

////					/* 远程指令收发服务器IP设置完成 */
////					_ucData[4] = 0Xff;												
////					NovaLink_SendAckWithCRC(&_ucData[1], 10);		
////					
////					/************************* 远程指令收发服务器端口号指令输入 *************************/								
////					GetwaySet_tcp_receive(&gd_TCPSocketDebug);
////					/* 查验远程指令收发服务器端口号设置格式是否正确 */
////					while((_ucData[3] != 11) || (_ucData[4] != 4) || (ulBytes != 12))
////					{					
////						/* 远程指令收发服务器端口号设置失败 */
////						_ucData[4] = 0X00;												
////						NovaLink_SendAckWithCRC(&_ucData[1], 10);			
////						GetwaySet_tcp_receive(&gd_TCPSocketDebug);
////						tx_thread_sleep(50);
////					}
////							
////					memset(GetwaySet_buf, '\0', sizeof(GetwaySet_buf));
////					hex4_to_dec_string(&_ucData[5],GetwaySet_buf);
////					printf("远程指令收发服务器端口号 = %s \r\n", GetwaySet_buf);
////					char *result7 = modify_csv_string((char *)Read_Device_Buffer,6,3,GetwaySet_buf);
////					str_cpy((char *)Read_Device_Buffer,result7);
////					// 及时释放，防止堆栈溢出，释放完置为 NULL
////					if (result7 != NULL) 
////					{
////							free(result7);
////							result7 = NULL; 
////					}
////					
////					/* 远程指令收发服务器端口号设置完成 */
////					_ucData[4] = 0Xff;												
////					NovaLink_SendAckWithCRC(&_ucData[1], 10);		
////							
////					/************************* 远程心跳包接收服务器IP地址指令输入 *************************/								
////					GetwaySet_tcp_receive(&gd_TCPSocketDebug);
////					/* 查验远程心跳包接收服务器IP设置格式是否正确 */
////					while((_ucData[3] != 0X13) || (_ucData[4] != 4) || (ulBytes != 12))
////					{					
////						/* 远程心跳包接收服务器IP设置失败 */
////						_ucData[4] = 0X00;												
////						NovaLink_SendAckWithCRC(&_ucData[1], 10);	
////						GetwaySet_tcp_receive(&gd_TCPSocketDebug);
////						tx_thread_sleep(50);
////					}
////							
////					memset(GetwaySet_buf, '\0', sizeof(GetwaySet_buf));
////					dec_array_to_string(&_ucData[5], GetwaySet_buf);				
////					printf("远程心跳包接收服务器IP = %s \r\n", GetwaySet_buf);
////					char *result8 =	modify_csv_string((char *)Read_Device_Buffer,4,3,GetwaySet_buf);				
////					str_cpy((char *)Read_Device_Buffer,result8);
////					// 及时释放，防止堆栈溢出，释放完置为 NULL
////					if (result8 != NULL) 
////					{
////							free(result8);
////							result8 = NULL; 
////					}					

////					/* 远程指令收发服务器IP设置完成 */
////					_ucData[4] = 0Xff;												
////					NovaLink_SendAckWithCRC(&_ucData[1], 10);	

////					/************************* 远程心跳包接收服务器端口号指令输入 *************************/								
////					GetwaySet_tcp_receive(&gd_TCPSocketDebug);
////					/* 查验远程心跳包接收服务器端口号设置格式是否正确 */
////					while((_ucData[3] != 0X14) || (_ucData[4] != 4) || (ulBytes != 12))
////					{					
////						/* 远程心跳包接收服务器端口号设置失败 */
////						_ucData[4] = 0X00;												
////						NovaLink_SendAckWithCRC(&_ucData[1], 10);			
////						GetwaySet_tcp_receive(&gd_TCPSocketDebug);
////						tx_thread_sleep(50);
////					}
////							
////					memset(GetwaySet_buf, '\0', sizeof(GetwaySet_buf));
////					hex4_to_dec_string(&_ucData[5],GetwaySet_buf);
////					printf("远程心跳包接收服务器端口号 = %s \r\n", GetwaySet_buf);
////					char *result9 = modify_csv_string((char *)Read_Device_Buffer,23,3,GetwaySet_buf);
////					str_cpy((char *)Read_Device_Buffer,result9);
////					// 及时释放，防止堆栈溢出，释放完置为 NULL
////					if (result9 != NULL) 
////					{
////							free(result9);
////							result9 = NULL; 
////					}
////					
////					/* 远程指令收发服务器端口号设置完成 */
////					_ucData[4] = 0Xff;												
////					NovaLink_SendAckWithCRC(&_ucData[1], 10);	
////					
////					/************************* 修改eeprom里的Device.csv内容 *************************/					
////					App_Printf("%s\r\n", Read_Device_Buffer);
////					I2C_EE_BufferWrite(Read_Device_Buffer, Device_adr, sizeof(Read_Device_Buffer));	
//					
//				break;					
//						
//				default:
//				/* 发送接收数据功能码校验错误反馈信息 */
//				NovaLink_SendAckWithCRC(InfoBack_buf.FucErr_InfoBack, 7);	
//				break;				
//			}
//		}

	}

	err_ret:
	Agreement_Mode = 0;
}


/* NovaLink通信协议解析函数,配置模式下使用 */
void NovaLink_ETH_Setting(uint8_t *_ucData, uint32_t _ulBytes)
{
	uint8_t Agreement_Mode = 0;
	uint8_t crc16 = 0;		
	__IO uint32_t ulBytes = 0;
	ulBytes = _ulBytes;
	
	if(_ucData[1] != 0)
	{		
		_Hex_DEBUG_ARRAY(&_ucData[1], ulBytes);
		/* 计算CRC校验和，这里是将接收到的数据包含CRC16值一起做CRC16，结果是0，表示正确接收 */
		crc16 = gd_CRC16_Modbus(&_ucData[1], ulBytes);
		if (crc16 != 0)
		{
			/* 发送接收数据CRC校验错误反馈信息 */
			NovaLink_SendAckWithCRC(InfoBack_buf.CRCErr_InfoBack, 7);
			goto err_ret;
		}
		else
		{
//			ret = gd_EthSendData(&gd_TCPSocketDebug, "接收数据CRC校验正确...\r\n", );
//			if (ret != 0)
//			{
//				App_Printf("%s --> gd_EthSendData Error(%d).", __func__, ret);
//			}			
			Agreement_Mode = 1;
		}
		/* 检验包头包尾的高低位是否正确 */
		if(Agreement_Mode == 1)
		{			
			if(_ucData[1] == BAOTOU_H && _ucData[2] == BAOTOU_L && _ucData[ulBytes - 3] == BAOWEI_H && _ucData[ulBytes - 2] == BAOWEI_L)
			{
				Agreement_Mode = 2;
			}
			else 
			{
				/* 发送接收数据包头包尾校验错误反馈信息 */
				NovaLink_SendAckWithCRC(InfoBack_buf.PackQHErr_InfoBack, 7);		
				goto err_ret;	
			}							
		}
		/* 查验功能码 */
		if(Agreement_Mode == 2)
		{
			//Agreement_Mode = 3;
			switch(_ucData[3])
			{	
				case FUC_WorkMode:	
					switch(_ucData[5])
					{
						/* 查验工作模式编号码 */
						case FUC_WorkModeSample:
							WorkMode_Set = 0;
							/* 复位并恢复AD7768采集数据发送应用任务 */
							tx_thread_reset(&AppTaskFSMCTCB);
							tx_thread_resume(&AppTaskFSMCTCB);
							/* 进入数据采集模式 */
							_ucData[4] = 0Xff;												
							NovaLink_SendAckWithCRC(&_ucData[1], 7);	
						break;								
						default:
							/* 发送接收数据编号码校验错误反馈信息 */
							NovaLink_SendAckWithCRC(InfoBack_buf.NumErr_InfoBack, 7);	
						break;	
					}
				break;						
				case FUC_AD7768SPS:	
					switch(_ucData[5])
					{
						/* 查验采样率编号码 */
						case FUC_AD7768_1KSPS:
							ad7768sps = _ucData[5];
							ad7768Set = (ad7768sps << 8) | ad7768filter;
							/* AD7768采样率设置为1ksps */
							_ucData[4] = 0Xff;												
							NovaLink_SendAckWithCRC(&_ucData[1], 7);
							ad7768Set_Buf[0] = _ucData[5];
							ad7768Set_Buf[1] = ad7768filter;
							ee_WriteBytes(ad7768Set_Buf, AD7768_Set_adr, 64);			
							HAL_Delay(50);							
						break;	
						case FUC_AD7768_4KSPS:
							ad7768sps = _ucData[5];
							ad7768Set = (ad7768sps << 8) | ad7768filter;							
							/* AD7768采样率设置为4ksps */
							_ucData[4] = 0Xff;												
							NovaLink_SendAckWithCRC(&_ucData[1], 7);
							ad7768Set_Buf[0] = _ucData[5];
							ad7768Set_Buf[1] = ad7768filter;
							ee_WriteBytes(ad7768Set_Buf, AD7768_Set_adr, 64);
							HAL_Delay(50);
						break;
						case FUC_AD7768_8KSPS:
							ad7768sps = _ucData[5];
							ad7768Set = (ad7768sps << 8) | ad7768filter;							
							/* AD7768采样率设置为8ksps */
							_ucData[4] = 0Xff;												
							NovaLink_SendAckWithCRC(&_ucData[1], 7);
							ad7768Set_Buf[0] = _ucData[5];
							ad7768Set_Buf[1] = ad7768filter;
							ee_WriteBytes(ad7768Set_Buf, AD7768_Set_adr, 64);	
						break;
						case FUC_AD7768_16KSPS:
							ad7768sps = _ucData[5];
							ad7768Set = (ad7768sps << 8) | ad7768filter;							
							/* AD7768采样率设置为16ksps */
							_ucData[4] = 0Xff;												
							NovaLink_SendAckWithCRC(&_ucData[1], 7);
							ad7768Set_Buf[0] = _ucData[5];
							ad7768Set_Buf[1] = ad7768filter;
							ee_WriteBytes(ad7768Set_Buf, AD7768_Set_adr, 64);	
						break;														
						case FUC_AD7768_32KSPS:
							ad7768sps = _ucData[5];
							ad7768Set = (ad7768sps << 8) | ad7768filter;							
							/* AD7768采样率设置为32ksps */
							_ucData[4] = 0Xff;												
							NovaLink_SendAckWithCRC(&_ucData[1], 7);
							ad7768Set_Buf[0] = _ucData[5];
							ad7768Set_Buf[1] = ad7768filter;
							ee_WriteBytes(ad7768Set_Buf, AD7768_Set_adr, 64);	
						break;
						case FUC_AD7768_64KSPS:
							ad7768sps = _ucData[5];
							ad7768Set = (ad7768sps << 8) | ad7768filter;							
							/* AD7768采样率设置为64ksps */
							_ucData[4] = 0Xff;												
							NovaLink_SendAckWithCRC(&_ucData[1], 7);
							ad7768Set_Buf[0] = _ucData[5];
							ad7768Set_Buf[1] = ad7768filter;
							ee_WriteBytes(ad7768Set_Buf, AD7768_Set_adr, 64);		
						break;									
						default:
							/* 发送接收数据编号码校验错误反馈信息 */
							NovaLink_SendAckWithCRC(InfoBack_buf.NumErr_InfoBack, 7);	
						break;	
					}
				break;	
				case FUC_AD7768Filter:	
					switch(_ucData[5])
					{
						/* 查验采样率编号码 */
						case Filter_LowLatency:
							ad7768filter = _ucData[5];
							ad7768Set = (ad7768sps << 8) | ad7768filter;
							/* AD7768滤波器设置为宽带低纹波滤波器 */					
							_ucData[4] = 0Xff;												
							NovaLink_SendAckWithCRC(&_ucData[1], 7);							
							ad7768Set_Buf[0] = ad7768sps;
							ad7768Set_Buf[1] = _ucData[5];
							ee_WriteBytes(ad7768Set_Buf, AD7768_Set_adr, 64);								
						break;	
						case Filter_sinc5:
							ad7768filter = _ucData[5];
							ad7768Set = (ad7768sps << 8) | ad7768filter;								
							/* AD7768滤波器设置为Sinc5滤波器 */					
							_ucData[4] = 0Xff;												
							NovaLink_SendAckWithCRC(&_ucData[1], 7);		
							ad7768Set_Buf[0] = ad7768sps;
							ad7768Set_Buf[1] = _ucData[5];
							ee_WriteBytes(ad7768Set_Buf, AD7768_Set_adr, 64);								
						break;					
						default:
							/* 发送接收数据编号码校验错误反馈信息 */
							NovaLink_SendAckWithCRC(InfoBack_buf.NumErr_InfoBack, 7);	
						break;	
					}
				break;								
				case FUC_GetwaySet:	
					switch(_ucData[5])
					{
						/* 查验采样率编号码 */
						case FUC_EnterGetwaySet:
							/* 进入网关设置 */					
							_ucData[4] = 0Xff;												
							NovaLink_SendAckWithCRC(&_ucData[1], 7);
							TX_MEMSET(_ucData, '\0', sizeof(&_ucData));
							NovaLink_GetwaySet(_ucData, ulBytes);							
						break;	
						default:
							/* 发送接收数据编号码校验错误反馈信息 */
							NovaLink_SendAckWithCRC(InfoBack_buf.NumErr_InfoBack, 7);	
						break;	
					}
				break;	
				case FUC_SysReset:	
						if(_ucData[4] == 0x01 && _ucData[5] == 0x01)
						{						
								/* 复位CPU */
								NVIC_SystemReset();	
						}
						else
						{
							/* 发送接收数据编号码校验错误反馈信息 */
							NovaLink_SendAckWithCRC(InfoBack_buf.NumErr_InfoBack, 7);								
						}

				break;				
				default:
				/* 发送接收数据功能码校验错误反馈信息 */
				NovaLink_SendAckWithCRC(InfoBack_buf.FucErr_InfoBack, 7);	
				break;				
			}
		}

	}
	err_ret:
	Agreement_Mode = 0;
}
















///***************************** end *********************************/
