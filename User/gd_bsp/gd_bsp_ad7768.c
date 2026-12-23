#include "includes.h"
#include "gd_bsp_ad7768.h"

//uint8_t SampleError_Flag = 0;
uint8_t AD7768_RevBuf1[AD7768_RevBufNum];
uint8_t AD7768_RevBuf2[AD7768_RevBufNum];
uint8_t SampleGroup_Flag = 0;
uint8_t SampleDaraSend_Flag = 0;
uint32_t AD7768_DataCnt = 3;

//uint8_t AD7768_RevBufTest[64900] = {0};

/*
*********************************************************************************************************
*	函 数 名: AD7768_ExtiTrgSample
*	功能说明: AD7768外部中断触发采样
*	形    参:  
*	返 回 值: 无
*********************************************************************************************************
*/
uint32_t ulS = 3;
void AD7768_ExtiTrgSample(void)
{
	uint32_t FMC_Data_32bit;
	/* 
			判断有没有采完样本数，若没采完 
			AD7768_SampleCnt：
	*/
	if(AD7768_DataCnt <= AD7768_SampleCnt) /* AD7768_SampleCnt 30002 */
	{
		/* 双缓存实时接收24位ad采集数据，大端，高位在前，只用低24位数据 */
		if(!SampleGroup_Flag)
		{			
			/* 计算目标地址一次	关键提升：减少2次内存读取和2次地址计算 */
			uint8_t *Bufdest = &AD7768_RevBuf1[AD7768_DataCnt];  						
			/* 通道0采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++  = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++  = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++  = (FMC_Data_32bit)       & 0xff;	
			/* 通道1采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++  = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++  = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++  = (FMC_Data_32bit)       & 0xff;			
			/* 通道2采样 */			
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++  = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++  = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++  = (FMC_Data_32bit)       & 0xff;	
			/* 通道3采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++  = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++  = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++  = (FMC_Data_32bit)       & 0xff;	
			/* 通道4采样 */			
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++  = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++  = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++  = (FMC_Data_32bit)       & 0xff;	
			/* 通道5采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++  = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++  = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++  = (FMC_Data_32bit)       & 0xff;		
			/* 通道6采样 */			
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++  = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++  = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++  = (FMC_Data_32bit)       & 0xff;	
			/* 通道7采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++  = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++  = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest 	  = (FMC_Data_32bit)       & 0xff;	
			/* 8通道采集一次结束标志位 */
			FMC_Data_32bit = 0xffff;
			FPGA_WR_REG0(FMC_Data_32bit);	
		}
		else
		{			
			/* 计算目标地址一次 */ 		
			uint8_t *Bufdest = &AD7768_RevBuf2[AD7768_DataCnt];  							
			/* 通道0采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++  = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++  = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++  = (FMC_Data_32bit)       & 0xff;	
			/* 通道1采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++  = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++  = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++  = (FMC_Data_32bit)       & 0xff;			
			/* 通道2采样 */			
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++  = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++  = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++  = (FMC_Data_32bit)       & 0xff;	
			/* 通道3采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++  = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++  = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++  = (FMC_Data_32bit)       & 0xff;	
			/* 通道4采样 */			
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++  = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++  = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++  = (FMC_Data_32bit)       & 0xff;	
			/* 通道5采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++  = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++  = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++  = (FMC_Data_32bit)       & 0xff;		
			/* 通道6采样 */			
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++  = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++  = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++  = (FMC_Data_32bit)       & 0xff;	
			/* 通道7采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++ = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++ = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest   = (FMC_Data_32bit)       & 0xff;		
			/* 8通道采集一次结束标志位 */
			FMC_Data_32bit = 0xffff;
			FPGA_WR_REG0(FMC_Data_32bit);				
		}	
		AD7768_DataCnt += 24;
	}
	/* 判断有没有采完样本数，若采完 */
	else
	{	
		/* 数据采集完成发送标志 */	
		SampleGroup_Flag = !SampleGroup_Flag;
		SampleDaraSend_Flag = 1;
		
		/* 增加 */
		ulSendNum0++;
		if(ulSendNum0 == 0)
			ulSendNum1++;
//		printf("Num1=%d, Num0=%d\r\n", ulSendNum1, ulSendNum0);
		
		tx_semaphore_put(&SemaphoreSend);
		
		AD7768_DataCnt = 3;
		/* 双缓存变换时，需要先读取第一个数据，否则相邻前后缓存数据缺一个 */
		if(!SampleGroup_Flag)
		{
			/* 大端，高位在前，只用低24位数据，前面有3位包头 */
			uint8_t *Bufdest = &AD7768_RevBuf1[3]; 			
			/* 通道0采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++ = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++ = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++ = (FMC_Data_32bit)       & 0xff;	
			/* 通道1采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++ = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++ = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++ = (FMC_Data_32bit)       & 0xff;			
			/* 通道2采样 */			
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++ = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++ = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++ = (FMC_Data_32bit)       & 0xff;	
			/* 通道3采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++ = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++ = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++ = (FMC_Data_32bit)       & 0xff;	
			/* 通道4采样 */			
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++ = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++ = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++ = (FMC_Data_32bit)       & 0xff;	
			/* 通道5采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++ = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++ = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++ = (FMC_Data_32bit)       & 0xff;		
			/* 通道6采样 */			
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++ = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++ = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++ = (FMC_Data_32bit)       & 0xff;	
			/* 通道7采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++ = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++ = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest   = (FMC_Data_32bit)       & 0xff;	
			/* 8通道采集一次结束标志位 */
			FMC_Data_32bit = 0xffff;
			FPGA_WR_REG0(FMC_Data_32bit);				
		}
		else
		{
			/* 大端，高位在前，只用低24位数据，前面有3位包头 */	
			uint8_t *Bufdest = &AD7768_RevBuf2[3]; 							
			/* 通道0采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++ = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++  = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++  = (FMC_Data_32bit)       & 0xff;	
			/* 通道1采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++ = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++ = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++ = (FMC_Data_32bit)       & 0xff;			
			/* 通道2采样 */			
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++ = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++ = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++ = (FMC_Data_32bit)       & 0xff;	
			/* 通道3采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++ = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++ = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++ = (FMC_Data_32bit)       & 0xff;	
			/* 通道4采样 */			
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++ = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++ = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++ = (FMC_Data_32bit)       & 0xff;	
			/* 通道5采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++ = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++ = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++ = (FMC_Data_32bit)       & 0xff;		
			/* 通道6采样 */			
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++ = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++ = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest++ = (FMC_Data_32bit)       & 0xff;
			/* 通道7采样 */
			FMC_Data_32bit = FPGA_RD_REG0();
			*Bufdest++ = (FMC_Data_32bit >> 16) & 0xff;		
			*Bufdest++ = (FMC_Data_32bit >> 8)  & 0xff;		
			*Bufdest   = (FMC_Data_32bit)       & 0xff;	
			/* 8通道采集一次结束标志位 */
			FMC_Data_32bit = 0xffff;
			FPGA_WR_REG0(FMC_Data_32bit);				
		}
		AD7768_DataCnt = 27;	
	}			
	
}

/* 
    74HC595串转并数据位定义：
    hc595_data[15:0]   :        
    hc595_data[15]     :      GPIO0
    hc595_data[14]     :      GPIO1
    hc595_data[13]     :      GPIO2
    hc595_data[12]     :      GPIO3
    hc595_data[11]     :      ST0
    hc595_data[10]     :      DEC1
    hc595_data[9]      :      ST1
    hc595_data[8]      :      DEC0
    hc595_data[7]      :      GPIO4 
    hc595_data[6：0]   ：     未使用
    0011 1111 0000 0000
*/
/* AD7768配置初始化 */
void AD7768_Config(void)
{	
	uint32_t fmc_data = 0x0;
	HAL_Delay(500);
	/* ad7768设置成快速模式64k采样率 */	
	fmc_data = 0xd400;
	FPGA_WR_REG0((uint32_t)fmc_data);	
	HAL_Delay(50);
	fmc_data = 0x1111;
	FPGA_WR_REG0((uint32_t)fmc_data);	
	HAL_Delay(50);
}

/* AD7768低功耗模式 */
void AD7768_StopMode(void)
{	
	uint32_t fmc_data = 0x0;
	/* ad7768设置成低功耗单次模式，关闭8通道数据推送 */	
	fmc_data = 0x3f00;
	FPGA_WR_REG0((uint32_t)fmc_data);	
	HAL_Delay(50);
	fmc_data = 0x1111;
	FPGA_WR_REG0((uint32_t)fmc_data);	
	HAL_Delay(50);
}

/* AD7768重启上次配置 */
void AD7768_Reset(void)
{	
	uint32_t fmc_data = 0x0;
	/* fmc发送ad7768采样率设置指令 */	
	fmc_data = ad7768Set;
	FPGA_WR_REG0((uint32_t)fmc_data);	
	HAL_Delay(50);
	fmc_data = 0x1111;
	FPGA_WR_REG0((uint32_t)fmc_data);	
	HAL_Delay(50);
}
/*
*********************************************************************************************************
*	函 数 名: AD7768_64kSample
*	功能说明: AD7768外部中断触发采样
*	形    参:  
*	返 回 值: 无
*********************************************************************************************************
*/
//void AD7768_64kSample(void)
//{
//	static uint32_t FMC_Data_32bit;
//	FMC_Data_32bit = FPGA_RD_REG0();
//	//大端，高位在前
//	AD7768_RevBufTest[AD7768_DataCnt    ] = (FMC_Data_32bit >> 16) & 0xff;		
//	AD7768_RevBufTest[AD7768_DataCnt + 1] = (FMC_Data_32bit >> 8)  & 0xff;		
//	AD7768_RevBufTest[AD7768_DataCnt + 2] = (FMC_Data_32bit)       & 0xff;		
//	AD7768_DataCnt += 3;
//}





















