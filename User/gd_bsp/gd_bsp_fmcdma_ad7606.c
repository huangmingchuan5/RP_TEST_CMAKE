/*
*********************************************************************************************************
*
*   模块名称 : AD7606采集驱动模块
*   文件名称 : gd_bsp_fmcdma_ad7606.c
*   版    本 : V1.0
*   说    明 : AD7606 FMC DMA采集方式，支持双缓冲.
*
*   修改记录 :
*       版本号  日期         作者       说明
*       V1.0    2024-08-1 gongdivip   正式发布
*       V1.1
*
*   Copyright (C), 2021-2030
*
*********************************************************************************************************
*/
#include "includes.h"
#include "gd_bsp_fmcdma_ad7606.h"

#if OPEN_AD76061 == 1
TIM_HandleTypeDef tim8handle     = {0}; 
DMA_HandleTypeDef AD76061_TIMDMA = {0};
#endif
#if OPEN_AD76062 == 1
TIM_HandleTypeDef tim3handle     = {0}; 
DMA_HandleTypeDef AD76062_TIMDMA = {0};
#endif

#if OPEN_AD76061 == 1
AD7606_VAR_T g_tAD76061 = {0}; /* 定义1个全局变量，保存一些参数 */
#endif
#if OPEN_AD76062 == 1
AD7606_VAR_T g_tAD76062 = {0}; /* 定义1个全局变量，保存一些参数 */
#endif

/* 8路同步采集，每次采集16字节数据，防止DMA突发方式1KB边界问题，即每次采集不要有跨边界的情况 */
#if OPEN_AD76061 == 1
__attribute__((aligned(16)))     int16_t g_sAd76061Buf[AD76061_SEND_BYTES];
#endif
#if OPEN_AD76062 == 1
__attribute__((aligned(16)))     int16_t g_sAd76062Buf[AD76061_SEND_BYTES];
#endif

/* AD7606过采样标识符 */
static const char * AD7606_SampleStr[] =
{
	"无过采样, 最高支持采样率200Ksps",
	"2倍过采样, 最高支持采样率100Ksps",
	"4倍过采样, 最高支持采样率50Ksps",
	"8倍过采样, 最高支持采样率25Ksps",
	"16倍过采样, 最高支持采样率12.5Ksps",
	"32倍过采样, 最高支持采样率6.25Ksps",
	"64倍过采样, 最高支持采样率3.125Ksps",
};

/****************************************************************************
* 名    称：gd_InitAD7606Hard
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：无
****************************************************************************/
static void gd_InitAD7606Hard(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitTypeDef GPIO_InitStructure = {0};
	
	/* 使能 GPIO时钟 */
	__HAL_RCC_GPIOD_CLK_ENABLE();
	__HAL_RCC_GPIOE_CLK_ENABLE();
#if OPEN_AD76062 == 1
	__HAL_RCC_GPIOG_CLK_ENABLE();	
#endif
	/* 使能FMC时钟 */
	__HAL_RCC_FMC_CLK_ENABLE();

	/* 设置 FMC 相关的IO为复用推挽输出 */
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF12_FMC;

	GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_7 | GPIO_PIN_8 |
	                      GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_14 | GPIO_PIN_15;
	HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
	
	GPIO_InitStruct.Pin = GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 |
	                      GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
	HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);
	
#if OPEN_AD76062 == 1
	/* 因为第二片AD7606片选引脚使用的是FMC_NE2—PG9 */
	GPIO_InitStruct.Pin = GPIO_PIN_9;
	HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);
#endif

#if OPEN_AD76061 == 1
	/* CONVST 启动ADC转换的GPIO = PC6 */
	AD76061_CONVST_RCC_GPIO_CLK_ENABLE();

	GPIO_InitStructure.Mode  = GPIO_MODE_OUTPUT_PP;    /* 设置推挽输出 */
	GPIO_InitStructure.Pull  = GPIO_NOPULL;            /* 上下拉电阻不使能 */
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_MEDIUM; /* GPIO速度等级 */
	GPIO_InitStructure.Pin   = AD76061_CONVST_PIN;
	HAL_GPIO_Init(AD76061_CONVST_GPIO_PORT, &GPIO_InitStructure);

	/* 设置过采样的IO */
	AD76061_OS0_GPIO_CLK_ENABLE();
	AD76061_OS1_GPIO_CLK_ENABLE();
	AD76061_OS2_GPIO_CLK_ENABLE();
	
	GPIO_InitStructure.Mode  = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStructure.Pull  = GPIO_PULLUP;
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_MEDIUM;
	GPIO_InitStructure.Pin   = AD76061_OS0_PIN;
	HAL_GPIO_Init(AD76061_OS0_GPIO_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.Pin   = AD76061_OS1_PIN;
	HAL_GPIO_Init(AD76061_OS1_GPIO_PORT, &GPIO_InitStructure);
	
	GPIO_InitStructure.Pin   = AD76061_OS2_PIN;
	HAL_GPIO_Init(AD76061_OS2_GPIO_PORT, &GPIO_InitStructure);
	
	/* 设置输入量程的GPIO */
	AD76061_RANGE_GPIO_CLK_ENABLE();

	GPIO_InitStructure.Mode  = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStructure.Pull  = GPIO_PULLUP;
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_MEDIUM;
	GPIO_InitStructure.Pin   = AD76061_RANGE_PIN;
	HAL_GPIO_Init(AD76061_RANGE_GPIO_PORT, &GPIO_InitStructure);

	/* 设置硬件复位的GPIO */
	AD76061_RESET_GPIO_CLK_ENABLE();

	GPIO_InitStructure.Mode  = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStructure.Pull  = GPIO_PULLUP;
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_MEDIUM;
	GPIO_InitStructure.Pin   = AD76061_RESET_PIN;
	HAL_GPIO_Init(AD76061_RESET_GPIO_PORT, &GPIO_InitStructure);
#endif
#if OPEN_AD76062 == 1
	/* CONVST 启动ADC转换的GPIO = PC7 */
	AD76062_CONVST_RCC_GPIO_CLK_ENABLE();

	GPIO_InitStructure.Mode  = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStructure.Pull  = GPIO_NOPULL;       
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_MEDIUM;    
	GPIO_InitStructure.Pin   = AD76062_CONVST_PIN;
	HAL_GPIO_Init(AD76062_CONVST_GPIO_PORT, &GPIO_InitStructure);

	/* 设置过采样的IO */
	AD76062_OS0_GPIO_CLK_ENABLE();
	AD76062_OS1_GPIO_CLK_ENABLE();
	AD76062_OS2_GPIO_CLK_ENABLE();
	
	GPIO_InitStructure.Mode  = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStructure.Pull  = GPIO_PULLUP;
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_MEDIUM;
	GPIO_InitStructure.Pin   = AD76062_OS0_PIN;
	HAL_GPIO_Init(AD76062_OS0_GPIO_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.Pin   = AD76062_OS1_PIN;
	HAL_GPIO_Init(AD76062_OS1_GPIO_PORT, &GPIO_InitStructure);
	
	GPIO_InitStructure.Pin   = AD76062_OS2_PIN;
	HAL_GPIO_Init(AD76062_OS2_GPIO_PORT, &GPIO_InitStructure);
	
	/* 设置输入量程的GPIO */
	AD76062_RANGE_GPIO_CLK_ENABLE();

	GPIO_InitStructure.Mode  = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStructure.Pull  = GPIO_PULLUP;
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_MEDIUM;
	GPIO_InitStructure.Pin   = AD76062_RANGE_PIN;
	HAL_GPIO_Init(AD76062_RANGE_GPIO_PORT, &GPIO_InitStructure);

	/* 设置硬件复位的GPIO */
	AD76062_RESET_GPIO_CLK_ENABLE();

	GPIO_InitStructure.Mode  = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStructure.Pull  = GPIO_PULLUP;
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_MEDIUM;
	GPIO_InitStructure.Pin   = AD76062_RESET_PIN;
	HAL_GPIO_Init(AD76062_RESET_GPIO_PORT, &GPIO_InitStructure);
#endif	
}

/****************************************************************************
* 名    称：gd_InitAD7606FSMC
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：无
****************************************************************************/
static void gd_InitAD7606FSMC(void)
{
	SRAM_HandleTypeDef hsram1 = {0};
	FMC_NORSRAM_TimingTypeDef SRAM_Timing1 = {0};

	/*
		AD7606规格书要求(3.3V时，通信电平Vdriver)：RD读信号低电平脉冲宽度最短21ns，对应FMC的DataSetupTime
		CS片选和RD读信号独立方式的高电平脉冲最短宽度15ns。
		CS片选和RD读信号并联方式的高电平脉冲最短宽度22ns。
		这里将22ns作为最小值更合理些，对应FMC的AddressSetupTime

		5-x-5-x-x-x  : RD高持续25ns， 低电平持续25ns. 读取8路样本数据到内存差不多就是400ns。
	*/
#if OPEN_AD76061 == 1	
	hsram1.Instance  = FMC_NORSRAM_DEVICE;
	hsram1.Extended  = FMC_NORSRAM_EXTENDED_DEVICE;

	/* FMC使用的HCLK3，主频200MHz，1个FMC时钟周期就是5ns */
	SRAM_Timing1.AddressSetupTime      = 5;  /* 5*5ns=25ns，地址建立时间，范围0 -15个FMC时钟周期个数 */
	SRAM_Timing1.AddressHoldTime       = 2;  /* 地址保持时间，配置为模式A时，用不到此参数 范围1 -15个时钟周期个数 */
	SRAM_Timing1.DataSetupTime         = 5;  /* 5*5ns=25ns，数据建立时间，范围1 -255个时钟周期个数 */
	SRAM_Timing1.BusTurnAroundDuration = 1;  /* 此配置用不到这个参数 */
	SRAM_Timing1.CLKDivision           = 2;  /* 此配置用不到这个参数 */
	SRAM_Timing1.DataLatency           = 2;  /* 此配置用不到这个参数 */
	SRAM_Timing1.AccessMode            = FMC_ACCESS_MODE_A; /* 配置为模式A */

	hsram1.Init.NSBank                 = FMC_NORSRAM_BANK1;              /* 使用的BANK1，即使用的片选FMC_NE1 */
	hsram1.Init.DataAddressMux         = FMC_DATA_ADDRESS_MUX_DISABLE;   /* 禁止地址数据复用 */
	hsram1.Init.MemoryType             = FMC_MEMORY_TYPE_SRAM;           /* 存储器类型SRAM */
	hsram1.Init.MemoryDataWidth        = FMC_NORSRAM_MEM_BUS_WIDTH_32;	 /* 32位总线宽度 */ /* 尝试更换成 FMC_NORSRAM_MEM_BUS_WIDTH_16 试一试 */
	hsram1.Init.BurstAccessMode        = FMC_BURST_ACCESS_MODE_DISABLE;  /* 关闭突发模式 */
	hsram1.Init.WaitSignalPolarity     = FMC_WAIT_SIGNAL_POLARITY_LOW;   /* 用于设置等待信号的极性，关闭突发模式，此参数无效 */
	hsram1.Init.WaitSignalActive       = FMC_WAIT_TIMING_BEFORE_WS;      /* 关闭突发模式，此参数无效 */
	hsram1.Init.WriteOperation         = FMC_WRITE_OPERATION_ENABLE;     /* 用于使能或者禁止写保护 */
	hsram1.Init.WaitSignal             = FMC_WAIT_SIGNAL_DISABLE;        /* 关闭突发模式，此参数无效 */
	hsram1.Init.ExtendedMode           = FMC_EXTENDED_MODE_DISABLE;      /* 禁止扩展模式 FMC_EXTENDED_MODE_DISABLE*/
	hsram1.Init.AsynchronousWait       = FMC_ASYNCHRONOUS_WAIT_DISABLE;  /* 用于异步传输期间，使能或者禁止等待信号，这里选择关闭 */
	hsram1.Init.WriteBurst             = FMC_WRITE_BURST_DISABLE;        /* 禁止写突发 */
	hsram1.Init.ContinuousClock        = FMC_CONTINUOUS_CLOCK_SYNC_ONLY; /* 仅同步模式才做时钟输出 */
	hsram1.Init.WriteFifo              = FMC_WRITE_FIFO_ENABLE;          /* 使能写FIFO */

	/* 初始化SRAM控制器 */
	if(HAL_SRAM_Init(&hsram1, &SRAM_Timing1, &SRAM_Timing1) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}
#endif
#if OPEN_AD76062 == 1 
	SRAM_HandleTypeDef hsram2 = {0};
	FMC_NORSRAM_TimingTypeDef SRAM_Timing2 = {0};
	
	hsram2.Instance  = FMC_NORSRAM_DEVICE;
	hsram2.Extended  = FMC_NORSRAM_EXTENDED_DEVICE;

	/* FMC使用的HCLK3，主频200MHz，1个FMC时钟周期就是5ns */
	SRAM_Timing2.AddressSetupTime      = 5;  /* 5*5ns=25ns，地址建立时间，范围0 -15个FMC时钟周期个数 */
	SRAM_Timing2.AddressHoldTime       = 2;  /* 地址保持时间，配置为模式A时，用不到此参数 范围1 -15个时钟周期个数 */
	SRAM_Timing2.DataSetupTime         = 5;  /* 5*5ns=25ns，数据建立时间，范围1 -255个时钟周期个数 */
	SRAM_Timing2.BusTurnAroundDuration = 1;  /* 此配置用不到这个参数 */
	SRAM_Timing2.CLKDivision           = 2;  /* 此配置用不到这个参数 */
	SRAM_Timing2.DataLatency           = 2;  /* 此配置用不到这个参数 */
	SRAM_Timing2.AccessMode            = FMC_ACCESS_MODE_A; /* 配置为模式A */

	hsram2.Init.NSBank                 = FMC_NORSRAM_BANK2;              /* 使用的BANK2，即使用的片选FMC_NE2 */
	hsram2.Init.DataAddressMux         = FMC_DATA_ADDRESS_MUX_DISABLE;   /* 禁止地址数据复用 */
	hsram2.Init.MemoryType             = FMC_MEMORY_TYPE_SRAM;           /* 存储器类型SRAM */
	hsram2.Init.MemoryDataWidth        = FMC_NORSRAM_MEM_BUS_WIDTH_32;	 /* 32位总线宽度 */ /* 尝试更换成 FMC_NORSRAM_MEM_BUS_WIDTH_16 试一试 */
	hsram2.Init.BurstAccessMode        = FMC_BURST_ACCESS_MODE_DISABLE;  /* 关闭突发模式 */
	hsram2.Init.WaitSignalPolarity     = FMC_WAIT_SIGNAL_POLARITY_LOW;   /* 用于设置等待信号的极性，关闭突发模式，此参数无效 */
	hsram2.Init.WaitSignalActive       = FMC_WAIT_TIMING_BEFORE_WS;      /* 关闭突发模式，此参数无效 */
	hsram2.Init.WriteOperation         = FMC_WRITE_OPERATION_ENABLE;     /* 用于使能或者禁止写保护 */
	hsram2.Init.WaitSignal             = FMC_WAIT_SIGNAL_DISABLE;        /* 关闭突发模式，此参数无效 */
	hsram2.Init.ExtendedMode           = FMC_EXTENDED_MODE_DISABLE;      /* 禁止扩展模式 */
	hsram2.Init.AsynchronousWait       = FMC_ASYNCHRONOUS_WAIT_DISABLE;  /* 用于异步传输期间，使能或者禁止等待信号，这里选择关闭 */
	hsram2.Init.WriteBurst             = FMC_WRITE_BURST_DISABLE;        /* 禁止写突发 */
	hsram2.Init.ContinuousClock        = FMC_CONTINUOUS_CLOCK_SYNC_ONLY; /* 仅同步模式才做时钟输出 */
	hsram2.Init.WriteFifo              = FMC_WRITE_FIFO_ENABLE;          /* 使能写FIFO */

	/* 初始化SRAM控制器 */
	if(HAL_SRAM_Init(&hsram2, &SRAM_Timing2, &SRAM_Timing2) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}
#endif
}

/****************************************************************************
* 名    称：gd_InitAD7606
* 功    能：无
* 入口参数：无
* 出口参数：无
* 说    明：无
* 调用方法：无
****************************************************************************/
void gd_InitAD7606(void)
{
	gd_InitAD7606Hard();
	gd_InitAD7606FSMC();
	
#if OPEN_AD76061 == 1	
	gd_AD76061SetOS(AD_OS_X64);             /* 8倍过采样 */
	gd_AD76061SetInputRange(AD_RANGE_05);  /* 输入量程为正负5V */
	gd_AD76061Reset();                     /* 复位 */
	AD76061_CONVST_1();					   /* 启动转换的GPIO，平时设置为高 */
#endif	
#if OPEN_AD76062 == 1	
	gd_AD76062SetOS(AD_OS_X8);            
	gd_AD76062SetInputRange(AD_RANGE_05); 
	gd_AD76062Reset();                    
	AD76062_CONVST_1();	
#endif	
}

#if OPEN_AD76061 == 1
/*
****************************************************************************
* 函 数 名： gd_AD76061SetOS
* 功能说明： 配置AD7606数字滤波器，也就设置过采样倍率
*            通过设置 AD7606_OS0、OS1、OS2口线的电平组合状态决定过采样倍率。
*            启动AD转换之后，AD7606内部自动实现剩余样本的采集，然后求平均值输出。
*
*            过采样倍率越高，转换时间越长。
*            0、无过采样时，AD转换时间 = 3.45us - 4.15us
*            1、2倍过采样时 = 7.87us - 9.1us
*            2、4倍过采样时 = 16.05us - 18.8us
*            3、8倍过采样时 = 33us - 39us
*            4、16倍过采样时 = 66us - 78us
*            5、32倍过采样时 = 133us - 158us
*            6、64倍过采样时 = 257us - 315us
* 形    参： _ucOS : 过采样倍率, 0 - 6
* 返 回 值： 无
****************************************************************************
*/
void gd_AD76061SetOS(uint8_t _ucOS)
{
	g_tAD76061.ucOS = _ucOS;
	switch(_ucOS)
	{
	case AD_OS_X2:
		AD76061_OS2_0();
		AD76061_OS1_0();
		AD76061_OS0_1();
		break;

	case AD_OS_X4:
		AD76061_OS2_0();
		AD76061_OS1_1();
		AD76061_OS0_0();
		break;

	case AD_OS_X8:
		AD76061_OS2_0();
		AD76061_OS1_1();
		AD76061_OS0_1();
		break;

	case AD_OS_X16:
		AD76061_OS2_1();
		AD76061_OS1_0();
		AD76061_OS0_0();
		break;

	case AD_OS_X32:
		AD76061_OS2_1();
		AD76061_OS1_0();
		AD76061_OS0_1();
		break;

	case AD_OS_X64:
		AD76061_OS2_1();
		AD76061_OS1_1();
		AD76061_OS0_0();
		break;

	case AD_OS_NO:
	default:
		g_tAD76061.ucOS = AD_OS_NO;
		AD76061_OS2_0();
		AD76061_OS1_0();
		AD76061_OS0_0();
		break;
	}
}

/*
****************************************************************************
* 函 数 名： gd_AD76061SetInputRange
* 功能说明： 配置AD7606模拟信号输入量程
* 形    参： _ucRange : 0 表示正负5V   1表示正负10V
* 返 回 值： 无
****************************************************************************
*/
void gd_AD76061SetInputRange(uint8_t _ucRange)
{
	g_tAD76061.ucRange = _ucRange;

	if(_ucRange == AD_RANGE_05)
	{
		AD76061_RANGE_0(); /* 设置为正负5V */
	}
	else if(_ucRange == AD_RANGE_10)
	{
		AD76061_RANGE_1(); /* 设置为正负10V */
	}
}

/*
****************************************************************************
* 函 数 名： gd_AD76061Reset
* 功能说明： 硬件复位AD7606，复位之后恢复到正常工作状态
* 形    参： 无
* 返 回 值： 无
****************************************************************************
*/
void gd_AD76061Reset(void)
{
	AD76061_RESET_0(); /* 退出复位状态 */
					   
	AD76061_RESET_1(); /* 进入复位状态 */
	AD76061_RESET_1(); /* 仅用于延迟。 RESET复位高电平脉冲宽度最小50ns */
	AD76061_RESET_1(); 
	AD76061_RESET_1(); 
					   
	AD76061_RESET_0(); /* 退出复位状态 */
}

/*
*********************************************************************************************************
*	函 数 名: gd_AD76061StartConvst
*	功能说明: 启动1次ADC转换
*	形    参: 无
*	返 回 值: 无
*********************************************************************************************************
*/
void gd_AD76061StartConvst(void)
{
	/* page 7：  CONVST 高电平脉冲宽度和低电平脉冲宽度最短 25ns */
	/* CONVST平时为高 */
	AD76061_CONVST_0();
	AD76061_CONVST_0();
	AD76061_CONVST_0();

	AD76061_CONVST_1();
}
#endif
#if OPEN_AD76062 == 1
/*
****************************************************************************
* 函 数 名： gd_AD76062SetOS
* 功能说明： 配置AD7606数字滤波器，也就设置过采样倍率
*            通过设置 AD7606_OS0、OS1、OS2口线的电平组合状态决定过采样倍率。
*            启动AD转换之后，AD7606内部自动实现剩余样本的采集，然后求平均值输出。
*
*            过采样倍率越高，转换时间越长。
*            0、无过采样时，AD转换时间 = 3.45us - 4.15us
*            1、2倍过采样时 = 7.87us - 9.1us
*            2、4倍过采样时 = 16.05us - 18.8us
*            3、8倍过采样时 = 33us - 39us
*            4、16倍过采样时 = 66us - 78us
*            5、32倍过采样时 = 133us - 158us
*            6、64倍过采样时 = 257us - 315us
* 形    参： _ucOS : 过采样倍率, 0 - 6
* 返 回 值： 无
****************************************************************************
*/
void gd_AD76062SetOS(uint8_t _ucOS)
{
	g_tAD76062.ucOS = _ucOS;
	
	switch(_ucOS)
	{
	case AD_OS_X2:
		AD76062_OS2_0();
		AD76062_OS1_0();
		AD76062_OS0_1();
		break;

	case AD_OS_X4:
		AD76062_OS2_0();
		AD76062_OS1_1();
		AD76062_OS0_0();
		break;

	case AD_OS_X8:
		AD76062_OS2_0();
		AD76062_OS1_1();
		AD76062_OS0_1();
		break;

	case AD_OS_X16:
		AD76062_OS2_1();
		AD76062_OS1_0();
		AD76062_OS0_0();
		break;

	case AD_OS_X32:
		AD76062_OS2_1();
		AD76062_OS1_0();
		AD76062_OS0_1();
		break;

	case AD_OS_X64:
		AD76062_OS2_1();
		AD76062_OS1_1();
		AD76062_OS0_0();
		break;

	case AD_OS_NO:
	default:
		g_tAD76062.ucOS = AD_OS_NO;
		AD76062_OS2_0();
		AD76062_OS1_0();
		AD76062_OS0_0();
		break;
	}
}

/*
****************************************************************************
* 函 数 名： gd_AD76062SetInputRange
* 功能说明： 配置AD7606模拟信号输入量程
* 形    参： _ucRange : 0 表示正负5V   1表示正负10V
* 返 回 值： 无
****************************************************************************
*/
void gd_AD76062SetInputRange(uint8_t _ucRange)
{
	g_tAD76062.ucRange = _ucRange;

	if(_ucRange == AD_RANGE_05)
	{
		AD76062_RANGE_0(); /* 设置为正负5V */
	}
	else if(_ucRange == AD_RANGE_10)
	{
		AD76062_RANGE_1(); /* 设置为正负10V */
	}
}

/*
****************************************************************************
* 函 数 名： gd_AD76062Reset
* 功能说明： 硬件复位AD7606，复位之后恢复到正常工作状态
* 形    参： 无
* 返 回 值： 无
****************************************************************************
*/
void gd_AD76062Reset(void)
{
	AD76062_RESET_0();  /* 退出复位状态 */

	AD76062_RESET_1();  /* 进入复位状态 */
	AD76062_RESET_1();  /* 仅用于延迟。 RESET复位高电平脉冲宽度最小50ns */
	AD76062_RESET_1();
	AD76062_RESET_1();

	AD76062_RESET_0();  /* 退出复位状态 */
}

/*
*********************************************************************************************************
*	函 数 名: gd_AD76062StartConvst
*	功能说明: 启动1次ADC转换
*	形    参: 无
*	返 回 值: 无
*********************************************************************************************************
*/
void gd_AD76062StartConvst(void)
{
	/* page 7：  CONVST 高电平脉冲宽度和低电平脉冲宽度最短 25ns */
	/* CONVST平时为高 */
	AD76062_CONVST_0();
	AD76062_CONVST_0();
	AD76062_CONVST_0();

	AD76062_CONVST_1();
}
#endif

#if OPEN_AD76061 == 1
/*
*********************************************************************************************************
*	函 数 名: gd_AD76061StartRecord
*	功能说明: 开始采集
*	形    参: _ulFreq : 采样频率，单位Hz，1k，2k，5k，10k，20K，50k，100k，200k
*	返 回 值: 无
*********************************************************************************************************
*/
void gd_AD76061StartRecord(uint32_t _ulFreq)
{
	gd_AD76061StopRecord();
	gd_AD76061Reset();		 /* 复位硬件 */
	gd_AD76061StartConvst(); /* 启动采样，避免第1组数据全0的问题 */
	
	gd_AD76061SetTIMOutPWM(AD76061_CONVST_TIMX, _ulFreq);
}
#endif
#if OPEN_AD76062 == 1
/*
*********************************************************************************************************
*	函 数 名: gd_AD76062StartRecord
*	功能说明: 开始采集
*	形    参: _ulFreq : 采样频率，单位Hz，1k，2k，5k，10k，20K，50k，100k，200k
*	返 回 值: 无
*********************************************************************************************************
*/
void gd_AD76062StartRecord(uint32_t _ulFreq)
{	
	gd_AD76062StopRecord();
	gd_AD76062Reset();		 /* 复位硬件 */
	gd_AD76062StartConvst(); /* 启动采样，避免第1组数据全0的问题 */
	
	gd_AD76062SetTIMOutPWM(AD76062_CONVST_TIMX, _ulFreq);	
}
#endif

#if OPEN_AD76061 == 1
/*
*********************************************************************************************************
*	函 数 名: gd_AD76061StopRecord
*	功能说明: 停止采集定时器
*	形    参: 无
*	返 回 值: 无
*********************************************************************************************************
*/
void gd_AD76061StopRecord(void)
{		
	/* 配置CONVST PC6 输出低电平，关闭TIM */
	HAL_GPIO_DeInit(AD76061_CONVST_GPIO_PORT, AD76061_CONVST_PIN);		
	AD76061_CONVST_TIM8_CLK_DISABLE();
	AD76061_TIMx_UP_DMA_STREAM_CLK_DISABLE();

	{
		GPIO_InitTypeDef GPIO_InitStruct = {0};
		AD76061_CONVST_RCC_GPIO_CLK_ENABLE();
		
		GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP; 
		GPIO_InitStruct.Pull  = GPIO_NOPULL;		 
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM; 
		GPIO_InitStruct.Pin   = AD76061_CONVST_PIN;
		HAL_GPIO_Init(AD76061_CONVST_GPIO_PORT, &GPIO_InitStruct);
	}

	//AD76061_CONVST_1();
}
#endif
#if OPEN_AD76062 == 1
/*
*********************************************************************************************************
*	函 数 名: gd_AD76062StopRecord
*	功能说明: 停止采集定时器
*	形    参: 无
*	返 回 值: 无
*********************************************************************************************************
*/
void gd_AD76062StopRecord(void)
{
	/* 配置CONVST PC7 输出低电平，关闭TIM */
	HAL_GPIO_DeInit(AD76062_CONVST_GPIO_PORT, AD76062_CONVST_PIN);
	AD76062_CONVST_TIM3_CLK_DISABLE();
	AD76062_TIMx_UP_DMA_STREAM_CLK_DISABLE();

	{
		GPIO_InitTypeDef GPIO_InitStruct = {0};
		AD76062_CONVST_RCC_GPIO_CLK_ENABLE();
		
		GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP; 
		GPIO_InitStruct.Pull  = GPIO_NOPULL;	     
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM; 
		GPIO_InitStruct.Pin   = AD76062_CONVST_PIN;
		HAL_GPIO_Init(AD76062_CONVST_GPIO_PORT, &GPIO_InitStruct);
	}
	
	//AD76062_CONVST_1(); 
}
#endif

#if OPEN_AD76061 == 1
/*
*********************************************************************************************************
*	函 数 名: gd_AD76061SetTIMOutPWM
*	功能说明: 用于设置定时UP更新触发DMA传输，并设置定时器PWM作为AD7606的触发时钟
*	形    参: TIMx : TIM1 - TIM17
*			  _ulFreq : PWM信号频率，单位Hz，范围1Hz - 200KHz
*	返 回 值: 无
*********************************************************************************************************
*/
void gd_AD76061SetTIMOutPWM(TIM_TypeDef* TIMx, uint32_t _ulFreq)
{
	GPIO_InitTypeDef   GPIO_InitStruct = {0};	
	TIM_OC_InitTypeDef sConfigOC = {0};
  
	uint16_t usPeriod;
	uint16_t usPrescaler;
	uint32_t uiTIMxCLK;
	uint32_t pulse;

	/* 配置时钟 */
	AD76061_CONVST_RCC_GPIO_CLK_ENABLE();
	AD76061_CONVST_TIM8_CLK_ENABLE();
	AD76061_TIMx_UP_DMA_STREAM_CLK_ENABLE();
	
	/* 配置引脚 */
	GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull      = GPIO_PULLUP;
	GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = AD76061_CONVST_AF;
	GPIO_InitStruct.Pin       = AD76061_CONVST_PIN;
	HAL_GPIO_Init(AD76061_CONVST_GPIO_PORT, &GPIO_InitStruct);
	
	/*-----------------------------------------------------------------------
		bsp.c 文件中 void SystemClock_Config(void) 函数对时钟的配置如下:

	    System Clock source       = PLL (HSE)
	    SYSCLK(Hz)                = 400000000 (CPU Clock)
	    HCLK(Hz)                  = 200000000 (AXI and AHBs Clock)
	    AHB Prescaler             = 2
	    D1 APB3 Prescaler         = 2 (APB3 Clock  100MHz)
	    D2 APB1 Prescaler         = 2 (APB1 Clock  100MHz)
	    D2 APB2 Prescaler         = 2 (APB2 Clock  100MHz)
	    D3 APB4 Prescaler         = 2 (APB4 Clock  100MHz)

	    因为APB1 prescaler != 1, 所以 APB1上的TIMxCLK = APB1 x 2 = 200MHz;
	    因为APB2 prescaler != 1, 所以 APB2上的TIMxCLK = APB2 x 2 = 200MHz;
	    APB4上面的TIMxCLK没有分频，所以就是100MHz;

	    APB1 定时器有 TIM2, TIM3 ,TIM4, TIM5, TIM6, TIM7, TIM12, TIM13, TIM14，LPTIM1
	    APB2 定时器有 TIM1, TIM8 , TIM15, TIM16，TIM17

	    APB4 定时器有 LPTIM2，LPTIM3，LPTIM4，LPTIM5

	----------------------------------------------------------------------- */
	if((TIMx == TIM1) || (TIMx == TIM8) || (TIMx == TIM15) || (TIMx == TIM16) || (TIMx == TIM17))
	{
		/* APB2 定时器时钟 = 200M */
		uiTIMxCLK = SystemCoreClock / 2;
	}
	else
	{
		/* APB1 定时器 = 200M */
		uiTIMxCLK = SystemCoreClock / 2;
	}

	if(_ulFreq < 100)
	{
		usPrescaler = 10000 - 1;							/* 分频比 = 10000 */
		usPeriod = (uiTIMxCLK / 10000) / _ulFreq  - 1;		/* 自动重装的值， usPeriod最小值200, 单位50us */
		pulse = usPeriod;                               	/* 设置低电平时间50us，注意usPeriod已经进行了减1操作 */
	}
	else if(_ulFreq < 3000)
	{
		usPrescaler = 100 - 1;							/* 分频比 = 100 */
		usPeriod = (uiTIMxCLK / 100) / _ulFreq  - 1;	/* 自动重装的值， usPeriod最小值666，单位500ns */
		pulse = usPeriod - 1;                           	/* 设置低电平时间1us，注意usPeriod已经进行了减1操作 */
	}
	else	/* 大于4K的频率，无需分频 */
	{
		usPrescaler = 0;								/* 分频比 = 1 */
		usPeriod = uiTIMxCLK / _ulFreq - 1;				/* 自动重装的值， usPeriod最小值1000，单位5ns */
		pulse = usPeriod - 199;              			/* 设置低电平时间1us，注意usPeriod已经进行了减1操作 */
	}

	/*  PWM频率 = TIMxCLK / usPrescaler + 1）/usPeriod + 1）*/
	tim8handle.Instance               = TIMx;
	tim8handle.Init.Prescaler         = usPrescaler;                    /* 用于设置定时器分频 */
	tim8handle.Init.Period            = usPeriod;                       /* 用于设置定时器周期 */
	tim8handle.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;         /* 用于指示定时器时钟 (CK_INT) 频率与死区发生器以及数字滤波器（ETR、 TIx）
	                                                                       所使用的死区及采样时钟 (tDTS) 之间的分频比*/
	tim8handle.Init.CounterMode       = TIM_COUNTERMODE_UP;             /* 用于设置计数模式，向上计数模式 */
	tim8handle.Init.RepetitionCounter = 0;                              /* 用于设置重复计数器，仅 TIM1 和 TIM8 有，其它定时器没有 */
	tim8handle.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE; /* 用于设置定时器的 ARR 自动重装寄存器是更新事件产生时写入有效 */

	if(HAL_TIM_PWM_DeInit(&tim8handle) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}

	if(HAL_TIM_PWM_Init(&tim8handle) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}
	
	/* 配置定时器PWM输出通道 */
	sConfigOC.OCMode       = TIM_OCMODE_PWM1;         /* 配置输出比较模式  TIM_OCMODE_INACTIVE */
	sConfigOC.OCPolarity   = TIM_OCPOLARITY_HIGH;     /* 设置输出高电平有效 */
	sConfigOC.OCFastMode   = TIM_OCFAST_DISABLE;      /* 关闭快速输出模式 */
	sConfigOC.OCNPolarity  = TIM_OCNPOLARITY_HIGH;    /* 配置互补输出高电平有效 */
	sConfigOC.OCIdleState  = TIM_OCIDLESTATE_SET;     /* 空闲状态时，设置输出比较引脚为高电平 */
	sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;  /* 空闲状态时，设置互补输出比较引脚为低电平 */
	sConfigOC.Pulse        = pulse;                   /* 占空比 */

	if(HAL_TIM_PWM_ConfigChannel(&tim8handle, &sConfigOC, AD76061_CONVST_TIMCH) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}

	/* 使能定时器中断  */
	__HAL_TIM_ENABLE_DMA(&tim8handle, TIM_DMA_UPDATE);
	
	/* 启动PWM输出 */
	if(HAL_TIM_PWM_Start(&tim8handle, AD76061_CONVST_TIMCH) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}

	/* 定时器UP更新触发DMA传输 */
	AD76061_TIMDMA.Instance                 = AD76061_TIMx_UP_DMA_STREAM;  /* 例化使用的DMA数据流 */
	AD76061_TIMDMA.Init.FIFOMode            = DMA_FIFOMODE_ENABLE;         /* 使能FIFO*/
	AD76061_TIMDMA.Init.FIFOThreshold       = DMA_FIFO_THRESHOLD_FULL;     /* 用于设置阀值 */
	AD76061_TIMDMA.Init.MemBurst            = DMA_MBURST_INC8;	           /* 用于存储器突发 */
	AD76061_TIMDMA.Init.PeriphBurst         = DMA_PBURST_INC8;	           /* 用于外设突发 */
	AD76061_TIMDMA.Init.Request             = AD76061_TIMx_UP_DMA_REQUEST; /* 请求类型 */
	AD76061_TIMDMA.Init.Direction           = DMA_PERIPH_TO_MEMORY;        /* 传输方向是从外设到存储器 */
	AD76061_TIMDMA.Init.PeriphInc           = DMA_PINC_DISABLE;            /* 外设地址自增禁止 */
	AD76061_TIMDMA.Init.MemInc              = DMA_MINC_ENABLE;             /* 存储器地址自增使能 */
	AD76061_TIMDMA.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;     /* 外设数据传输位宽选择半字，即16bit */
	AD76061_TIMDMA.Init.MemDataAlignment    = DMA_MDATAALIGN_HALFWORD;     /* 存储器数据传输位宽选择半字，即16bit */
	AD76061_TIMDMA.Init.Mode                = DMA_CIRCULAR; 		       /* 循环模式 */
	AD76061_TIMDMA.Init.Priority            = DMA_PRIORITY_HIGH;            /* 优先级低 */

	/* 复位DMA */
	if(HAL_DMA_DeInit(&AD76061_TIMDMA) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}

	/* 初始化DMA */
	if(HAL_DMA_Init(&AD76061_TIMDMA) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}

	/* 关联DMA句柄到TIM */
//	__HAL_LINKDMA(&tim8handle, hdma[TIM_DMA_ID_UPDATE], AD76061_TIMDMA);
	
	/* 配置DMA中断 */
	HAL_NVIC_SetPriority(AD76061_TIMx_UP_DMA_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(AD76061_TIMx_UP_DMA_IRQn);

	/* 注册半传输完成中断和传输完成中断 */
	HAL_DMA_RegisterCallback(&AD76061_TIMDMA, HAL_DMA_XFER_CPLT_CB_ID, AD76061_DmaCplCb);
	HAL_DMA_RegisterCallback(&AD76061_TIMDMA, HAL_DMA_XFER_HALFCPLT_CB_ID, AD76061_DmaHalfCplCb);

	/* 启动DMA传输 */
	//HAL_DMA_Start_IT(&AD76061_TIMDMA, (uint32_t)AD76061_BASE, (uint32_t)g_sAd76061Buf, AD76061_BUFSIZE);
	HAL_DMA_Start_IT(&AD76061_TIMDMA, (uint32_t)AD76061_BASE, (uint32_t)&g_sAd76061Buf[8], AD76061_BUFSIZE);
}
#endif
#if OPEN_AD76062 == 1
/*
*********************************************************************************************************
*	函 数 名: gd_AD76062SetTIMOutPWM
*	功能说明: 用于设置定时UP更新触发DMA传输，并设置定时器PWM作为AD7606的触发时钟
*	形    参: TIMx : TIM1 - TIM17
*			  _ulFreq : PWM信号频率，单位Hz，范围1Hz - 200KHz
*	返 回 值: 无
*********************************************************************************************************
*/
void gd_AD76062SetTIMOutPWM(TIM_TypeDef* TIMx, uint32_t _ulFreq)
{
	GPIO_InitTypeDef   GPIO_InitStruct = {0};	
	TIM_OC_InitTypeDef sConfigOC = {0};
  
	uint16_t usPeriod;
	uint16_t usPrescaler;
	uint32_t uiTIMxCLK;
	uint32_t pulse;

	/* 配置时钟 */
	AD76062_CONVST_RCC_GPIO_CLK_ENABLE();
	AD76062_CONVST_TIM3_CLK_ENABLE();
	AD76062_TIMx_UP_DMA_STREAM_CLK_ENABLE();	

	/* 配置引脚 */
	GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull      = GPIO_PULLUP;
	GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = AD76062_CONVST_AF;
	GPIO_InitStruct.Pin       = AD76062_CONVST_PIN;
	HAL_GPIO_Init(AD76062_CONVST_GPIO_PORT, &GPIO_InitStruct);

	/*-----------------------------------------------------------------------
		bsp.c 文件中 void SystemClock_Config(void) 函数对时钟的配置如下:

	    System Clock source       = PLL (HSE)
	    SYSCLK(Hz)                = 400000000 (CPU Clock)
	    HCLK(Hz)                  = 200000000 (AXI and AHBs Clock)
	    AHB Prescaler             = 2
	    D1 APB3 Prescaler         = 2 (APB3 Clock  100MHz)
	    D2 APB1 Prescaler         = 2 (APB1 Clock  100MHz)
	    D2 APB2 Prescaler         = 2 (APB2 Clock  100MHz)
	    D3 APB4 Prescaler         = 2 (APB4 Clock  100MHz)

	    因为APB1 prescaler != 1, 所以 APB1上的TIMxCLK = APB1 x 2 = 200MHz;
	    因为APB2 prescaler != 1, 所以 APB2上的TIMxCLK = APB2 x 2 = 200MHz;
	    APB4上面的TIMxCLK没有分频，所以就是100MHz;

	    APB1 定时器有 TIM2, TIM3 ,TIM4, TIM5, TIM6, TIM7, TIM12, TIM13, TIM14，LPTIM1
	    APB2 定时器有 TIM1, TIM8 , TIM15, TIM16，TIM17

	    APB4 定时器有 LPTIM2，LPTIM3，LPTIM4，LPTIM5

	----------------------------------------------------------------------- */
	if((TIMx == TIM1) || (TIMx == TIM8) || (TIMx == TIM15) || (TIMx == TIM16) || (TIMx == TIM17))
	{
		/* APB2 定时器时钟 = 200M */
		uiTIMxCLK = SystemCoreClock / 2;
	}
	else
	{
		/* APB1 定时器 = 200M */
		uiTIMxCLK = SystemCoreClock / 2;
	}

	if(_ulFreq < 100)
	{
		usPrescaler = 10000 - 1;							/* 分频比 = 10000 */
		usPeriod = (uiTIMxCLK / 10000) / _ulFreq  - 1;		/* 自动重装的值， usPeriod最小值200, 单位50us */
		pulse = usPeriod;                               	/* 设置低电平时间50us，注意usPeriod已经进行了减1操作 */
	}
	else if(_ulFreq < 3000)
	{
		usPrescaler = 100 - 1;							/* 分频比 = 100 */
		usPeriod = (uiTIMxCLK / 100) / _ulFreq  - 1;	/* 自动重装的值， usPeriod最小值666，单位500ns */
		pulse = usPeriod - 1;                           	/* 设置低电平时间1us，注意usPeriod已经进行了减1操作 */
	}
	else	/* 大于4K的频率，无需分频 */
	{
		usPrescaler = 0;								/* 分频比 = 1 */
		usPeriod = uiTIMxCLK / _ulFreq - 1;				/* 自动重装的值， usPeriod最小值1000，单位5ns */
		pulse = usPeriod - 199;              			/* 设置低电平时间1us，注意usPeriod已经进行了减1操作 */
	}

	/*  PWM频率 = TIMxCLK / usPrescaler + 1）/usPeriod + 1）*/
	tim3handle.Instance               = TIMx;
	tim3handle.Init.Prescaler         = usPrescaler;                    /* 用于设置定时器分频 */
	tim3handle.Init.Period            = usPeriod;                       /* 用于设置定时器周期 */
	tim3handle.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;         /* 用于指示定时器时钟 (CK_INT) 频率与死区发生器以及数字滤波器（ETR、 TIx）
	                                                                       所使用的死区及采样时钟 (tDTS) 之间的分频比*/
	tim3handle.Init.CounterMode       = TIM_COUNTERMODE_UP;             /* 用于设置计数模式，向上计数模式 */
	tim3handle.Init.RepetitionCounter = 0;                              /* 用于设置重复计数器，仅 TIM1 和 TIM8 有，其它定时器没有 */
	tim3handle.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE; /* 用于设置定时器的 ARR 自动重装寄存器是更新事件产生时写入有效 */

	if(HAL_TIM_PWM_DeInit(&tim3handle) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}

	if(HAL_TIM_PWM_Init(&tim3handle) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}
	
	/* 配置定时器PWM输出通道 */
	sConfigOC.OCMode       = TIM_OCMODE_PWM1;         /* 配置输出比较模式  TIM_OCMODE_INACTIVE */
	sConfigOC.OCPolarity   = TIM_OCPOLARITY_HIGH;     /* 设置输出高电平有效 */
	sConfigOC.OCFastMode   = TIM_OCFAST_DISABLE;      /* 关闭快速输出模式 */
	sConfigOC.OCNPolarity  = TIM_OCNPOLARITY_HIGH;    /* 配置互补输出高电平有效 */
	sConfigOC.OCIdleState  = TIM_OCIDLESTATE_SET;     /* 空闲状态时，设置输出比较引脚为高电平 */
	sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;  /* 空闲状态时，设置互补输出比较引脚为低电平 */
	sConfigOC.Pulse        = pulse;                   /* 占空比 */

	if(HAL_TIM_PWM_ConfigChannel(&tim3handle, &sConfigOC, AD76062_CONVST_TIMCH) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}	

	/* 使能定时器中断  */
	__HAL_TIM_ENABLE_DMA(&tim3handle, TIM_DMA_UPDATE);
	
	/* 启动PWM输出 */
	if(HAL_TIM_PWM_Start(&tim3handle, AD76062_CONVST_TIMCH) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}

	/* 定时器UP更新触发DMA传输 */
	AD76062_TIMDMA.Instance                 = AD76062_TIMx_UP_DMA_STREAM;  /* 例化使用的DMA数据流 */
	AD76062_TIMDMA.Init.FIFOMode            = DMA_FIFOMODE_ENABLE;         /* 使能FIFO*/
	AD76062_TIMDMA.Init.FIFOThreshold       = DMA_FIFO_THRESHOLD_FULL;     /* 用于设置阀值 */
	AD76062_TIMDMA.Init.MemBurst            = DMA_MBURST_INC8;	           /* 用于存储器突发 */
	AD76062_TIMDMA.Init.PeriphBurst         = DMA_PBURST_INC8;	           /* 用于外设突发 */
	AD76062_TIMDMA.Init.Request             = AD76062_TIMx_UP_DMA_REQUEST; /* 请求类型  */
	AD76062_TIMDMA.Init.Direction           = DMA_PERIPH_TO_MEMORY;        /* 传输方向是从外设到存储器 */
	AD76062_TIMDMA.Init.PeriphInc           = DMA_PINC_DISABLE;            /* 外设地址自增禁止 */
	AD76062_TIMDMA.Init.MemInc              = DMA_MINC_ENABLE;             /* 存储器地址自增使能 */
	AD76062_TIMDMA.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;     /* 外设数据传输位宽选择半字，即16bit */
	AD76062_TIMDMA.Init.MemDataAlignment    = DMA_MDATAALIGN_HALFWORD;     /* 存储器数据传输位宽选择半字，即16bit */
	AD76062_TIMDMA.Init.Mode                = DMA_CIRCULAR; 		       /* 循环模式 */
	AD76062_TIMDMA.Init.Priority            = DMA_PRIORITY_HIGH;            /* 优先级低 */

	/* 复位DMA */
	if(HAL_DMA_DeInit(&AD76062_TIMDMA) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}

	/* 初始化DMA */
	if(HAL_DMA_Init(&AD76062_TIMDMA) != HAL_OK)
	{
		Error_Handler(__FILE__, __LINE__);
	}

//	__HAL_LINKDMA(&tim3handle, hdma[TIM_DMA_ID_UPDATE], AD76062_TIMDMA);
	
	/* 配置DMA中断 */
	HAL_NVIC_SetPriority(AD76062_TIMx_UP_DMA_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(AD76062_TIMx_UP_DMA_IRQn);

	/* 注册半传输完成中断和传输完成中断 */
	HAL_DMA_RegisterCallback(&AD76062_TIMDMA, HAL_DMA_XFER_CPLT_CB_ID, AD76062_DmaCplCb);
	HAL_DMA_RegisterCallback(&AD76062_TIMDMA, HAL_DMA_XFER_HALFCPLT_CB_ID, AD76062_DmaHalfCplCb);

	/* 启动DMA传输 */
	//HAL_DMA_Start_IT(&AD76062_TIMDMA, (uint32_t)AD76062_BASE, (uint32_t)g_sAd76062Buf, AD76062_BUFSIZE);	
	HAL_DMA_Start_IT(&AD76062_TIMDMA, (uint32_t)AD76062_BASE, (uint32_t)&g_sAd76062Buf[8], AD76062_BUFSIZE);
}
#endif

#if OPEN_AD76061 == 1
/*
*********************************************************************************************************
*	函 数 名: AD76061_TIMx_UP_DMA_IRQHandler
*	功能说明: DMA中断服务程序
*	形    参: 无
*	返 回 值: 无
*********************************************************************************************************
*/
void AD76061_TIMx_UP_DMA_IRQHandler(void)
{
	HAL_DMA_IRQHandler(&AD76061_TIMDMA);
#if USE_AD76061_DEBUG == 1	
//	printf("\r\n");
#endif	
}

/*
*********************************************************************************************************
*	函 数 名: AD76061_DmaHalfCplCb
*	功能说明: AD76061 DMA半传输完成回调函数
*	形    参: 无
*	返 回 值: 无
*********************************************************************************************************
*/
static void AD76061_DmaHalfCplCb(DMA_HandleTypeDef *hdma)
{
	UINT ret_tx;
	uint32_t SendMessage = 0x01;
	
#if USE_AD76061_DEBUG == 1 		
	/* 这里仅适用于AD76061_BUFSIZE配置为16时的调试信息打印 */
//	for(uint8_t i = 8; i < (8+AD76061_BUFSIZE/2); i++)
//	{
//		printf("AD76061 CH%d = %6d(%6dmv)\r\n", i-7, g_sAd76061Buf[i], ((g_sAd76061Buf[i] * 5000) / 32767));
////		printf("%d --- %6d\r\n",i, g_sAd76061Buf[i]);	
//	}
//	printf("HalfCplCb:%ld\r\n", tx_time_get());
#endif	

	ret_tx = tx_queue_send(&QueueAdcRecv, &SendMessage, TX_NO_WAIT);
	if(ret_tx != TX_SUCCESS)
	{
		log_info("%s --> QueueWifiSend send error! code = 0x%.2X.", __func__, ret_tx);
	}	
}

/*
*********************************************************************************************************
*	函 数 名: AD76061_DmaCplCb
*	功能说明: AD76061 DMA传输完成回调函数
*	形    参: 无
*	返 回 值: 无
************************************************************************************ *********************
*/
static void AD76061_DmaCplCb(DMA_HandleTypeDef *hdma)
{
	UINT ret_tx;
	uint32_t SendMessage = 0x02;
	
#if USE_AD76061_DEBUG == 1		
	/* 这里仅适用于AD76061_BUFSIZE配置为16时的调试信息打印 */
//	for(uint8_t i = (8+AD76061_BUFSIZE/2); i < (AD76061_SEND_BYTES-AD76061_WORDS/2); i++)
//	{
//		printf("AD76061 CH%d = %6d(%6dmv)\r\n", i - 15, g_sAd76061Buf[i], ((g_sAd76061Buf[i] * 5000) / 32767));
////		printf("%d --- %6d\r\n",i, g_sAd76061Buf[i]);			
//	}
	
//	printf("CplCb:%ld\r\n", tx_time_get());
#endif		
	
	ret_tx = tx_queue_send(&QueueAdcRecv, &SendMessage, TX_NO_WAIT);
	if(ret_tx != TX_SUCCESS)
	{
		log_info("%s --> QueueWifiSend send error! code = 0x%.2X.", __func__, ret_tx);
	}
}
#endif

#if OPEN_AD76062 == 1
/*
*********************************************************************************************************
*	函 数 名: AD76062_TIMx_UP_DMA_IRQHandler
*	功能说明: DMA中断服务程序
*	形    参: 无
*	返 回 值: 无
*********************************************************************************************************
*/
void AD76062_TIMx_UP_DMA_IRQHandler(void)
{	
	HAL_DMA_IRQHandler(&AD76062_TIMDMA);
#if USE_AD76062_DEBUG == 1		
	printf("\r\n");
#endif		
}

/*
*********************************************************************************************************
*	函 数 名: AD76062_DmaHalfCplCb
*	功能说明: AD76062 DMA半传输完成回调函数
*	形    参: 无
*	返 回 值: 无
*********************************************************************************************************
*/
static void AD76062_DmaHalfCplCb(DMA_HandleTypeDef *hdma)
{
	UINT ret_tx;
	uint32_t SendMessage = 0x03;
	
#if USE_AD76062_DEBUG == 1		
	for(uint8_t i = 0; i < 8; i++)
		printf("AD76062 CH%d = %6d\r\n", i + 1, g_sAd76062Buf[i]);
#endif	
	
	ret_tx = tx_queue_send(&QueueWifiSend, &SendMessage, TX_NO_WAIT);
	if(ret_tx != TX_SUCCESS)
	{
		log_info("%s --> QueueWifiSend send error! code = 0x%.2X.", __func__, ret_tx);
	}
}

/*
*********************************************************************************************************
*	函 数 名: AD76062_DmaCplCb
*	功能说明: AD76062 DMA传输完成回调函数
*	形    参: 无
*	返 回 值: 无
*********************************************************************************************************
*/
static void AD76062_DmaCplCb(DMA_HandleTypeDef *hdma)
{
	UINT ret_tx;
	uint32_t SendMessage = 0x04;
	
#if USE_AD76062_DEBUG == 1		
	for(uint8_t i = 8; i < 16; i++)
		printf("AD76062 CH%d = %6d\r\n", i - 7, g_sAd76062Buf[i]);
#endif	
	
	ret_tx = tx_queue_send(&QueueWifiSend, &SendMessage, TX_NO_WAIT);
	if(ret_tx != TX_SUCCESS)
	{
		log_info("%s --> QueueWifiSend send error! code = 0x%.2X.", __func__, ret_tx);
	}
}
#endif

/*
*********************************************************************************************************
*	函 数 名: gd_AD7606Mak
*	功能说明: 处理采样后的数据
*	形    参: 无
*	返 回 值: 无
*********************************************************************************************************
*/
static int16_t s_dat[8];
static int16_t s_volt[8];
void gd_AD7606Mak(void)
{
	uint8_t i;

	for(i = 0; i < 8; i++)
	{
		/*
			32767 = 5V , 这是理论值，实际可以根据5V基准的实际值进行公式矫正
			volt[i] = ((int16_t)dat[i] * 5000) / 32767;	计算实际电压值（近似估算的），如需准确，请进行校准
			volt[i] = dat[i] * 0.3051850947599719
		*/
		s_dat[i] = g_sAd76061Buf[i];
		if(g_tAD76061.ucRange == AD_RANGE_05)
		{
			s_volt[i] = (g_sAd76061Buf[i] * 5000) / 32767; /* 这里将采集到的数值转换成mv单位 */
		}
		else
		{
			s_volt[i] = (g_sAd76061Buf[i] * 10000) / 32767; /* 这里将采集到的数值转换成mv单位 */
		}

		printf("CH%d = %6d,%6dmv\r\n", i + 1, s_dat[i], s_volt[i]);
	}

	printf("\r\n");
}

/*
*********************************************************************************************************
*	函 数 名: gd_AD7606Disp
*	功能说明: 显示采样后的数据
*	形    参：无
*	返 回 值: 无
*********************************************************************************************************
*/
void gd_AD7606Disp(void)
{
	int16_t i;
	int16_t iTemp;

	/* 打印采集数据 */
//	printf(" OS  =  %s\r\n", AD7606_SampleStr[g_tAD7606.ucOS]);

	for(i = 0; i < 8; i++)
	{
		iTemp = s_volt[i];	/* uV  */

		if(s_dat[i] < 0)
		{
			iTemp = -iTemp;
			printf(" CH%d = %6d,0x%04X (-%d.%d%d%d V) \r\n", i + 1, s_dat[i], (uint16_t)s_dat[i], iTemp / 1000, (iTemp % 1000) / 100, (iTemp % 100) / 10, iTemp % 10);
		}
		else
		{
			printf(" CH%d = %6d,0x%04X ( %d.%d%d%d V) \r\n", i + 1, s_dat[i], (uint16_t)s_dat[i], iTemp / 1000, (iTemp % 1000) / 100, (iTemp % 100) / 10, iTemp % 10);
		}
	}

	printf("\r\n");
}

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
