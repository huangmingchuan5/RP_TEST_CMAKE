#ifndef __GD_BSP_DS3231_H
#define __GD_BSP_DS3231_H

#include "stm32h7xx_hal.h"

/*****************************************************************************

                                 配置引脚宏定义

******************************************************************************/
extern I2C_HandleTypeDef hi2c2;

/*****************************************************************************

                                   其他宏定义

******************************************************************************/
#define DS3231_COM_PORT     hi2c2 /*通讯端口*/
#define DS3231_ADDR			0xd0 /* DS3231 slave address (write) */

#define DS3231_SEC			0x00 //秒
#define DS3231_MIN			0x01 //分
#define DS3231_HOUR			0x02 //时
#define DS3231_DAY			0x03 //星期
#define DS3231_DATE			0x04 //日
#define DS3231_MONTH		0x05 //月
#define DS3231_YEAR			0x06 //年
//闹铃1
#define DS3231_Al1SEC		0x07 //秒
#define DS3231_AL1MIN		0x08 //分
#define DS3231_AL1HOUR		0x09 //时
#define DS3231_AL1DAY		0x0A //星期/日
//闹铃2
#define DS3231_AL2MIN		0x0b    //分
#define DS3231_AL2HOUR		0x0c    //时
#define DS3231_AL2DAY		0x0d    //星期/日
#define DS3231_CONTROL		0x0e    //控制寄存器
#define DS3231_STATUS		0x0f    //状态寄存器

#define BSY                    2 //忙
#define OSF                    7       //振荡器停止标志
#define DS3231_XTAL         0x10    //晶体老化寄存器
#define DS3231_TEMP_H       0x11    //温度寄存器高字节(8位)
#define DS3231_TEMP_L       0x12    //温度寄存器低字节(高2位)  

/*****************************************************************************

                                 定义结构体类型

******************************************************************************/
typedef struct
{
	uint8_t ucYear;
	uint8_t ucMonth;
	uint8_t ucDay;
	uint8_t ucWeek;
	uint8_t ucHour;
	uint8_t ucMinute;
	uint8_t ucSecond;
	float fTemp;
} timeType_T;

/*阴历日期*/
typedef struct
{
	uint8_t ucMonth;
	uint8_t ucDay;
	uint8_t ucLeapMonth; /*润月标志*/
} lunarTimeType_T;


/*****************************************************************************

                                  内部配置函数

******************************************************************************/
static void gd_InitDS3231Hard(void);


/*****************************************************************************

                                  外部调用函数

******************************************************************************/
void gd_InitDS3231(void);

uint8_t BCD2HEX(uint8_t val);
uint8_t B_BCD(uint8_t val);

void DS3231_Init(void);							 /* 初始化 */
timeType_T DS3231_Readtime(void);				 /* 读取时间 */
void DS3231_SetTime(timeType_T _tTime);			 /* 设置时间 */
lunarTimeType_T Conver2Lunar(timeType_T _tTime); /* 公历转农历 */

#endif /* __GD_BSP_DS3231_H */

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
