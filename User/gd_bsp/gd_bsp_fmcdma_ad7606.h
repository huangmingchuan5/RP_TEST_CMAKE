#ifndef __GD_BSP_FMCDMA_AD7606_H
#define __GD_BSP_FMCDMA_AD7606_H

#include "stm32h7xx_hal.h"

#define OPEN_AD76061         1
#define OPEN_AD76062         0

/*
	int16_t g_sAd76061Buf[AD76061_SEND_BYTES];

	“半完成中断数据包头”格式定义（字节）：
	START — | 00 | 01 | 02 | 03 | 04 | 05 | 06 | 07 | 08 | 09 | 10 | 11 | 12 | 13 | 14 | 15 |
			   00   00   00   00   00   00   00   00   00   00   00   00   00   00   00   00  
	00-01 — 芯片编号（01—ADC1；02—ADC2）
	02-03 — 采样频率（00—1kHz；02—5kHz；03-10kHz；04-16kHz；05-20kHz）
	04-05 — 总字节长度（包括包头+数据）	
	06-07 — 循环自增（每推送+1，第1包数据是1，第2包数据是2……以此类推）		
	08-15 — 预留字节（默认为0）			   
			  
	“完成中断数据包尾”格式定义（字节）：
	END   — | n-16 | n-15 | n-14 | n-13 | n-12 | n-11 | n-10 | n-09 | n-08 | n-07 | n-06 | n-05 | n-04 | n-03 | n-02 | n-01 |
			    00     00     00     00     00     00     00     00     00     00     00     00     00     00     00     00  
	(n-16)-(n-15) — 芯片编号（01—ADC1；02—ADC2）
	(n-14)-(n-13) — 采样频率（00—1kHz；02—5kHz；03-10kHz；04-16kHz；05-20kHz）
	(n-12)-(n-11) — 总字节长度（包括包头+数据）	
	(n-10)-(n-19) — 循环自增（每推送+1，第1包数据是1，第2包数据是2……以此类推）		
	(n-08)-(n-01) — 预留字节（默认为0）		
*/
#if OPEN_AD76061 == 1
#define AD76061_BUFSIZE              (16) /* 采样数据的缓冲区大小，单位：字（即2个字节） */
#define AD76061_WORDS                (16) /* 包头包尾的缓冲区大小，单位：字（即2个字节）*/
#define AD76061_SEND_BYTES           (AD76061_BUFSIZE + AD76061_WORDS)        /* 在半完成中断和完成中断后，每次应推送的数据大小，单位：字节 */
#define AD76061_SEND_BYTES_HALF      ((AD76061_BUFSIZE + AD76061_WORDS) / 2)  /* 缓冲区的一半 */
#endif

#if OPEN_AD76062 == 1
#define AD76062_BUFSIZE              (32000) 
#define AD76062_WORDS                (16) 
#define AD76062_SEND_BYTES           (AD76062_BUFSIZE + AD76062_WORDS)
#define AD76062_SEND_BYTES_HALF      ((AD76062_BUFSIZE + AD76062_WORDS) / 2)
#endif

/*****************************************************************************

                                 配置引脚宏定义

******************************************************************************/
#if OPEN_AD76061 == 1
/* CONVST 启动ADC转换的GPIO = PC6 */
#define AD76061_CONVST_RCC_GPIO_CLK_ENABLE	       __HAL_RCC_GPIOC_CLK_ENABLE
#define AD76061_CONVST_TIM8_CLK_ENABLE             __HAL_RCC_TIM8_CLK_ENABLE
#define AD76061_CONVST_RCC_GPIO_CLK_DISBALE        __HAL_RCC_GPIOC_CLK_DISABLE
#define AD76061_CONVST_TIM8_CLK_DISABLE            __HAL_RCC_TIM8_CLK_DISABLE
#define AD76061_CONVST_GPIO_PORT		           GPIOC
#define AD76061_CONVST_PIN		                   GPIO_PIN_6
#define AD76061_CONVST_AF		                   GPIO_AF3_TIM8
#define AD76061_CONVST_TIMX		                   TIM8
#define AD76061_CONVST_TIMCH	                   TIM_CHANNEL_1
#define AD76061_CONVST_1()		                   AD76061_CONVST_GPIO_PORT->BSRR = AD76061_CONVST_PIN
#define AD76061_CONVST_0()		                   AD76061_CONVST_GPIO_PORT->BSRR = ((uint32_t)AD76061_CONVST_PIN << 16U)

/* 设置过采样的IO */
#define AD76061_OS0_PIN                            GPIO_PIN_14
#define AD76061_OS0_GPIO_PORT                      GPIOB
#define AD76061_OS0_GPIO_CLK_ENABLE()              __HAL_RCC_GPIOB_CLK_ENABLE()
#define AD76061_OS0_1()		                       AD76061_OS0_GPIO_PORT->BSRR = AD76061_OS0_PIN
#define AD76061_OS0_0()		                       AD76061_OS0_GPIO_PORT->BSRR = ((uint32_t)AD76061_OS0_PIN << 16U)

#define AD76061_OS1_PIN                            GPIO_PIN_12
#define AD76061_OS1_GPIO_PORT                      GPIOH
#define AD76061_OS1_GPIO_CLK_ENABLE()              __HAL_RCC_GPIOH_CLK_ENABLE()
#define AD76061_OS1_1()		                       AD76061_OS1_GPIO_PORT->BSRR = AD76061_OS1_PIN
#define AD76061_OS1_0()		                       AD76061_OS1_GPIO_PORT->BSRR = ((uint32_t)AD76061_OS1_PIN << 16U)

#define AD76061_OS2_PIN                            GPIO_PIN_11
#define AD76061_OS2_GPIO_PORT                      GPIOH
#define AD76061_OS2_GPIO_CLK_ENABLE()              __HAL_RCC_GPIOH_CLK_ENABLE()
#define AD76061_OS2_1()		                       AD76061_OS2_GPIO_PORT->BSRR = AD76061_OS2_PIN
#define AD76061_OS2_0()		                       AD76061_OS2_GPIO_PORT->BSRR = ((uint32_t)AD76061_OS2_PIN << 16U)

/* 设置输入量程的GPIO */
#define AD76061_RANGE_PIN                          GPIO_PIN_10
#define AD76061_RANGE_GPIO_PORT                    GPIOH
#define AD76061_RANGE_GPIO_CLK_ENABLE()            __HAL_RCC_GPIOH_CLK_ENABLE()
#define AD76061_RANGE_1()                          AD76061_RANGE_GPIO_PORT->BSRR = AD76061_RANGE_PIN
#define AD76061_RANGE_0()                          AD76061_RANGE_GPIO_PORT->BSRR = ((uint32_t)AD76061_RANGE_PIN << 16U)

/* 设置硬件复位的GPIO */                           
#define AD76061_RESET_PIN                          GPIO_PIN_9
#define AD76061_RESET_GPIO_PORT                    GPIOH
#define AD76061_RESET_GPIO_CLK_ENABLE()            __HAL_RCC_GPIOH_CLK_ENABLE()
#define AD76061_RESET_1()                          AD76061_RESET_GPIO_PORT->BSRR = AD76061_RESET_PIN
#define AD76061_RESET_0()                          AD76061_RESET_GPIO_PORT->BSRR = ((uint32_t)AD76061_RESET_PIN << 16U)
#endif

#if OPEN_AD76062 == 1
/* CONVST 启动ADC转换的GPIO = PC7 */
#define AD76062_CONVST_RCC_GPIO_CLK_ENABLE	      __HAL_RCC_GPIOC_CLK_ENABLE
#define AD76062_CONVST_TIM3_CLK_ENABLE            __HAL_RCC_TIM3_CLK_ENABLE
#define AD76062_CONVST_RCC_GPIO_CLK_DISBALE       __HAL_RCC_GPIOC_CLK_DISABLE
#define AD76062_CONVST_TIM3_CLK_DISABLE           __HAL_RCC_TIM3_CLK_DISABLE
#define AD76062_CONVST_GPIO_PORT		          GPIOC
#define AD76062_CONVST_PIN		                  GPIO_PIN_7
#define AD76062_CONVST_AF		                  GPIO_AF2_TIM3
#define AD76062_CONVST_TIMX		                  TIM3
#define AD76062_CONVST_TIMCH	                  TIM_CHANNEL_2
#define AD76062_CONVST_1()		                  AD76062_CONVST_GPIO_PORT->BSRR = AD76062_CONVST_PIN
#define AD76062_CONVST_0()		                  AD76062_CONVST_GPIO_PORT->BSRR = ((uint32_t)AD76062_CONVST_PIN << 16U)
										          
/* 设置过采样的IO */                               
#define AD76062_OS0_PIN                           GPIO_PIN_3
#define AD76062_OS0_GPIO_PORT                     GPIOI
#define AD76062_OS0_GPIO_CLK_ENABLE()             __HAL_RCC_GPIOI_CLK_ENABLE()
#define AD76062_OS0_1()		                      AD76062_OS0_GPIO_PORT->BSRR = AD76062_OS0_PIN
#define AD76062_OS0_0()		                      AD76062_OS0_GPIO_PORT->BSRR = ((uint32_t)AD76062_OS0_PIN << 16U)
										          
#define AD76062_OS1_PIN                           GPIO_PIN_2
#define AD76062_OS1_GPIO_PORT                     GPIOI
#define AD76062_OS1_GPIO_CLK_ENABLE()             __HAL_RCC_GPIOI_CLK_ENABLE()
#define AD76062_OS1_1()		                      AD76062_OS1_GPIO_PORT->BSRR = AD76062_OS1_PIN
#define AD76062_OS1_0()		                      AD76062_OS1_GPIO_PORT->BSRR = ((uint32_t)AD76062_OS1_PIN << 16U)
										          
#define AD76062_OS2_PIN                           GPIO_PIN_1
#define AD76062_OS2_GPIO_PORT                     GPIOI
#define AD76062_OS2_GPIO_CLK_ENABLE()             __HAL_RCC_GPIOI_CLK_ENABLE()
#define AD76062_OS2_1()		                      AD76062_OS2_GPIO_PORT->BSRR = AD76062_OS2_PIN
#define AD76062_OS2_0()		                      AD76062_OS2_GPIO_PORT->BSRR = ((uint32_t)AD76062_OS2_PIN << 16U)
										          
/* 设置输入量程的GPIO */                           
#define AD76062_RANGE_PIN                         GPIO_PIN_0
#define AD76062_RANGE_GPIO_PORT                   GPIOI
#define AD76062_RANGE_GPIO_CLK_ENABLE()           __HAL_RCC_GPIOI_CLK_ENABLE()
#define AD76062_RANGE_1()                         AD76062_RANGE_GPIO_PORT->BSRR = AD76062_RANGE_PIN
#define AD76062_RANGE_0()                         AD76062_RANGE_GPIO_PORT->BSRR = ((uint32_t)AD76062_RANGE_PIN << 16U)
										          
/* 设置硬件复位的GPIO */                           
#define AD76062_RESET_PIN                         GPIO_PIN_6
#define AD76062_RESET_GPIO_PORT                   GPIOD
#define AD76062_RESET_GPIO_CLK_ENABLE()           __HAL_RCC_GPIOD_CLK_ENABLE()
#define AD76062_RESET_1()                         AD76062_RESET_GPIO_PORT->BSRR = AD76062_RESET_PIN
#define AD76062_RESET_0()                         AD76062_RESET_GPIO_PORT->BSRR = ((uint32_t)AD76062_RESET_PIN << 16U)
#endif

/*****************************************************************************

                                   其他宏定义

******************************************************************************/
#if OPEN_AD76061 == 1
#define AD76061_BASE                                  0x60000000 /* AD7606 FSMC总线地址，只能读，无需写 */
#endif                                                
#if OPEN_AD76062 == 1                                 
#define AD76062_BASE                                  0x64000000 /* AD7606 FSMC总线地址，只能读，无需写 */
#endif

#if OPEN_AD76061 == 1
#define AD76061_TIMx_UP_DMA_STREAM_CLK_ENABLE         __HAL_RCC_DMA2_CLK_ENABLE
#define AD76061_TIMx_UP_DMA_STREAM_CLK_DISABLE        __HAL_RCC_DMA2_CLK_DISABLE
#define AD76061_TIMx_UP_DMA_STREAM                    DMA2_Stream0
#define AD76061_TIMx_UP_DMA_REQUEST                   DMA_REQUEST_TIM8_UP
#define AD76061_TIMx_UP_DMA_IRQn                      DMA2_Stream0_IRQn
#define AD76061_TIMx_UP_DMA_IRQHandler                DMA2_Stream0_IRQHandler
#endif

#if OPEN_AD76062 == 1
#define AD76062_TIMx_UP_DMA_STREAM_CLK_ENABLE         __HAL_RCC_DMA2_CLK_ENABLE
#define AD76062_TIMx_UP_DMA_STREAM_CLK_DISABLE        __HAL_RCC_DMA2_CLK_DISABLE
#define AD76062_TIMx_UP_DMA_STREAM                    DMA2_Stream1
#define AD76062_TIMx_UP_DMA_REQUEST                   DMA_REQUEST_TIM3_UP
#define AD76062_TIMx_UP_DMA_IRQn                      DMA2_Stream1_IRQn
#define AD76062_TIMx_UP_DMA_IRQHandler                DMA2_Stream1_IRQHandler
#endif
/*****************************************************************************

                                 定义结构体类型

******************************************************************************/
/* 过采样倍率 */
typedef enum
{
	AD_OS_NO = 0,
	AD_OS_X2 = 1,
	AD_OS_X4 = 2,
	AD_OS_X8 = 3,
	AD_OS_X16 = 4,
	AD_OS_X32 = 5,
	AD_OS_X64 = 6
}AD7606_OS_E;

/* 输入量程 */
typedef enum
{
	AD_RANGE_05 = 0,
	AD_RANGE_10 = 1
}AD7606_RANGE_E;

typedef struct
{
	uint32_t ulFreq;
	uint8_t ucOS;    /* 过采样倍率，0 - 6. 0表示无过采样 */
	uint8_t ucRange; /* 输入量程，0表示正负5V, 1表示正负10V */
} AD7606_VAR_T;

#if OPEN_AD76061 == 1
extern AD7606_VAR_T g_tAD76061;
extern __attribute__((aligned(16)))     int16_t g_sAd76061Buf[];
#endif
#if OPEN_AD76062 == 1
extern AD7606_VAR_T g_tAD76062;
extern __attribute__((aligned(16)))     int16_t g_sAd76062Buf[];
#endif

/*****************************************************************************

                                  内部配置函数

******************************************************************************/
static void gd_InitAD7606Hard(void);
static void gd_InitAD7606FSMC(void);

#if OPEN_AD76061 == 1
static void AD76061_DmaHalfCplCb(DMA_HandleTypeDef *hdma);
static void AD76061_DmaCplCb(DMA_HandleTypeDef *hdma);
#endif
#if OPEN_AD76062 == 1
static void AD76062_DmaHalfCplCb(DMA_HandleTypeDef *hdma);
static void AD76062_DmaCplCb(DMA_HandleTypeDef *hdma);
#endif

/*****************************************************************************

                                  外部调用函数

******************************************************************************/
void gd_InitAD7606(void);

#if OPEN_AD76061 == 1
void gd_AD76061SetOS(uint8_t _ucOS);
void gd_AD76061SetInputRange(uint8_t _ucRange);
void gd_AD76061Reset(void);
void gd_AD76061StartConvst(void);
void gd_AD76061StartRecord(uint32_t _ulFreq);
void gd_AD76061StopRecord(void);
void gd_AD76061SetTIMOutPWM(TIM_TypeDef* TIMx, uint32_t _ulFreq);
#endif

#if OPEN_AD76062 == 1
void gd_AD76062SetOS(uint8_t _ucOS);
void gd_AD76062SetInputRange(uint8_t _ucRange);
void gd_AD76062Reset(void);
void gd_AD76062StartConvst(void);
void gd_AD76062StartRecord(uint32_t _ulFreq);
void gd_AD76062StopRecord(void);
void gd_AD76062SetTIMOutPWM(TIM_TypeDef* TIMx, uint32_t _ulFreq);
#endif

void gd_AD7606Mak(void);
void gd_AD7606Disp(void);

#endif /* __GD_BSP_FMCDMA_AD7606_H */

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
