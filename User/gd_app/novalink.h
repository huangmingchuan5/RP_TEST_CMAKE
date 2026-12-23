#ifndef _NOVALINK_H_
#define _NOVALINK_H_

#include "includes.h"

/************************ 包头 ************************/
#define BAOTOU_H		       			 	0x47
#define BAOTOU_L		        			0x44
/************************ 包尾 ************************/
#define BAOWEI_H		        			0x48
#define BAOWEI_L		        			0x45
/********************* 功能码列表 *********************/
#define FUC_WorkMode		    			0x01
#define FUC_AD7768SPS		    			0x02
#define FUC_AD7768Filter		    	0x03
#define FUC_GetwaySet		    			0x04
#define FUC_GetwayMACSet		    	0x05
#define FUC_LocalIPSet		    	  0x06
#define FUC_DefualtGetwayIPSet		0x07
#define FUC_SysReset	            0x0d
/********************** 编号列表 **********************/
/* 工作模式编号 */
#define FUC_WorkModeSample		    0x00
#define FUC_WorkModeSet		 		    0x01
/* 采样率编号 */
#define FUC_AD7768_1KSPS		    	0xc5
#define FUC_AD7768_4KSPS		    	0xe5
#define FUC_AD7768_8KSPS		    	0xc4
#define FUC_AD7768_16KSPS		    	0xc1
#define FUC_AD7768_32KSPS		    	0xe4
#define FUC_AD7768_64KSPS		    	0xd4	
/* 滤波器编号 */
#define Filter_LowLatency	    		0x00
#define Filter_sinc5		    			0x01
/* 网关设置编号 */
#define FUC_EnterGetwaySet		 		0x01
/* 网关MAC地址设置位数编号 */
#define FUC_GetwayMACSet_6		    0x06	


/* 定协议返回信息结构体 */
struct InfoBack_Buf
{
	/* 接收数据CRC校验错误返回信息 */
	uint8_t CRCErr_InfoBack[11];
	/* 接收数据包头包尾校验错误返回信息 */
	uint8_t PackQHErr_InfoBack[11];
	/* 接收数据包功能码校验错误返回信息 */
	uint8_t FucErr_InfoBack[11];
	/* 接收数据包编号码校验错误返回信息 */
	uint8_t NumErr_InfoBack[11];	
};

#define _Hex_DEBUG_ARRAY_ON   1
#define _Hex_DEBUG_ARRAY(array, num)    do{\
                                         int32_t i;\
                                         uint8_t* a = array;\
                                         if(_Hex_DEBUG_ARRAY_ON)\
                                         {\
                                            printf("<<-_Hex-DEBUG-ARRAY->>\n");\
                                            for (i = 0; i < (num); i++)\
                                            {\
                                                printf("%02x   ", (a)[i]);\
                                                if ((i + 1 ) %10 == 0)\
                                                {\
                                                    printf("\n");\
                                                }\
                                            }\
                                            printf("\n");\
                                        }\
                                       }while(0)


extern uint8_t WorkMode_Set;
extern uint16_t ad7768Set;	
extern uint8_t	ad7768Set_Buf[64];
extern uint8_t ad7768filter;
extern uint8_t ad7768sps;	
/* NovaLink_ETH通信协议解析函数,采集模式下使用 */
void NovaLink_ETH_Sampling(uint8_t *_ucData, uint32_t _ulBytes);

/* NovaLink_ETH通信协议解析函数,配置模式下使用 */
void NovaLink_ETH_Setting(uint8_t *_ucData, uint32_t _ulBytes);


#endif

/***************************** end *********************************/
