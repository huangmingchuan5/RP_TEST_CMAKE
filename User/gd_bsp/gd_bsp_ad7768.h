#ifndef __GD_BSP_AD7768_H
#define __GD_BSP_AD7768_H

#include "stm32h7xx_hal.h"

/* 
		AD7768_RevBufNum最好比AD7768_SampleNum大一点
		缓存数量和发送数量设置的刚好容易溢出
*/
#define  AD7768_RevBufNum	 31000  
/* 包头：3  数据：30000  包尾：3 */
#define  AD7768_SampleNum	 30009 
/* 30006 -3 -24 - 1 */
#define  AD7768_SampleCnt	 30002 

//extern uint8_t SampleError_Flag;
extern uint8_t AD7768_RevBuf1[AD7768_RevBufNum];
extern uint8_t AD7768_RevBuf2[AD7768_RevBufNum];
extern uint8_t SampleGroup_Flag;
extern uint32_t AD7768_DataCnt;
extern uint8_t SampleDaraSend_Flag;
//extern uint8_t AD7768_RevBufTest[64900];
//void AD7768_64kSample(void);

void AD7768_ExtiTrgSample(void);
void AD7768_ParaInit(void);
void AD7768_Config(void);
void AD7768_StopMode(void);
void AD7768_Reset(void);
#endif /* __GD_BSP_AD7768_H */

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/


