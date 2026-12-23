#ifndef __GD_BSP_CAN_H
#define __GD_BSP_CAN_H

#include "stm32h7xx_hal.h"

#define OPEN_CAN1         1
#define OPEN_CAN2         0

/*****************************************************************************

                                    定义结构体类型

******************************************************************************/


/*****************************************************************************

                                 配置引脚宏定义

******************************************************************************/
#if OPEN_CAN1 == 1
extern FDCAN_RxHeaderTypeDef g_Can1RxHeader;
extern uint8_t g_Can1RxData[8];
#endif

#if OPEN_CAN2 == 1
extern FDCAN_RxHeaderTypeDef g_Can2RxHeader;
extern uint8_t g_Can2RxData[8];
#endif

/*****************************************************************************

                                  内部配置函数

******************************************************************************/


/*****************************************************************************

                                  外部调用函数

******************************************************************************/
#if OPEN_CAN1 == 1
void bsp_InitCan1(void);
void bsp_DeInitCan1(void);
void can1_SendPacket(uint32_t _CANID, uint8_t *_DataBuf, uint8_t _Len);
#endif

#if OPEN_CAN2 == 1
void bsp_InitCan2(void);
void bsp_DeInitCan2(void);
void can2_SendPacket(uint32_t _CANID, uint8_t *_DataBuf, uint8_t _Len);
#endif

#endif /* __GD_BSP_CAN_H */

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
