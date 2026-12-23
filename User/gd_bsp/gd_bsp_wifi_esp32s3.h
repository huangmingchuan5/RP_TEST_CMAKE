#ifndef __GD_BSP_WIFI_ESP32S3_H
#define __GD_BSP_WIFI_ESP32S3_H

#include "includes.h"
#include "stm32h7xx_hal.h"

/*****************************************************************************

                                 配置引脚宏定义

******************************************************************************/
#define WIFI_LOW                           GPIO_PIN_RESET
#define WIFI_HIG                           GPIO_PIN_SET

#define WIFI_ENABLE_PIN                    GPIO_PIN_15
#define WIFI_ENABLE_GPIO_PORT              GPIOG
#define WIFI_ENABLE_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOG_CLK_ENABLE()
#define WIFI_ENABLE_SET_HIGH()    		   WIFI_ENABLE_GPIO_PORT->BSRR = WIFI_ENABLE_PIN
#define WIFI_ENABLE_SET_LOW()    		   WIFI_ENABLE_GPIO_PORT->BSRR = ((uint32_t)WIFI_ENABLE_PIN << 16U)

#define WIFI_NSS_PIN                       GPIO_PIN_10
#define WIFI_NSS_GPIO_PORT                 GPIOG
#define WIFI_NSS_GPIO_CLK_ENABLE()         __HAL_RCC_GPIOG_CLK_ENABLE()
#define WIFI_NSS_SET_HIGH()    		       WIFI_NSS_GPIO_PORT->BSRR = WIFI_NSS_PIN
#define WIFI_NSS_SET_LOW()    		       WIFI_NSS_GPIO_PORT->BSRR = ((uint32_t)WIFI_NSS_PIN << 16U)


#define WIFI_INT0_PIN                      GPIO_PIN_1
#define WIFI_INT0_GPIO_PORT                GPIOE
#define WIFI_INT0_GPIO_CLK_ENABLE()        __HAL_RCC_GPIOE_CLK_ENABLE()
#define WIFI_INT0_SET_HIGH()    		   WIFI_INT0_GPIO_PORT->BSRR = WIFI_INT0_PIN
#define WIFI_INT0_SET_LOW()    		       WIFI_INT0_GPIO_PORT->BSRR = ((uint32_t)WIFI_INT0_PIN << 16U)
#define WIFI_INT0_TOGGLE()                 if((WIFI_INT0_GPIO_PORT->ODR & WIFI_INT0_PIN) == WIFI_INT0_PIN){WIFI_INT0_GPIO_PORT->BSRR = (uint32_t)WIFI_INT0_PIN << 16U;}else{WIFI_INT0_GPIO_PORT->BSRR = WIFI_INT0_PIN;}

#define WIFI_INT1_PIN                      GPIO_PIN_0
#define WIFI_INT1_GPIO_PORT                GPIOE
#define WIFI_INT1_GPIO_CLK_ENABLE()        __HAL_RCC_GPIOE_CLK_ENABLE()
#define WIFI_INT1_SET_HIGH()    		   WIFI_INT1_GPIO_PORT->BSRR = WIFI_INT1_PIN
#define WIFI_INT1_SET_LOW()    		       WIFI_INT1_GPIO_PORT->BSRR = ((uint32_t)WIFI_INT1_PIN << 16U)

/* 启动或关闭WIFI模块 */
#define WIFI_ENABLE_OPEN()                 WIFI_ENABLE_SET_HIGH()
#define WIFI_ENABLE_CLOSE()                WIFI_ENABLE_SET_LOW()

/* 向ESP32指示当前状态：空闲/忙 */
#define WIFI_STATUS_IS_BUSY()              WIFI_INT1_SET_LOW()
#define WIFI_STATUS_IS_IDLE()              WIFI_INT1_SET_HIGH()

/*****************************************************************************

                                   其他宏定义

******************************************************************************/
/* SPI收发数据最大字节数 */
#define PACK_DATA_LEN        8*1024

#define WifiSend(_data, _Bytes)            gd_usartx_send(uart4handle, _data, _Bytes)

extern SPI_HandleTypeDef hspi1;

/*****************************************************************************

                                    定义结构体类型

******************************************************************************/
#pragma pack(1)
typedef struct tagWifiConfig_T
{    
	/* 指令头 */
	volatile uint8_t ucaConfigHead[10];  /* 配置头应固定接收到 AT+CONFIG */	
	/* WIFI */
    volatile uint8_t ucaWifiSSID[32];    /* WIFI热点名称 */	
    volatile uint8_t ucaWifiPWD[32];     /* WIFI热点密码 */		
    volatile uint8_t ucWifiAuthMode;     /* WIFI热点加密类型 0—OPEN；1—WEP；2—WPA；3—WPA2；6—WPA3 */	
    /* 服务器 */
    volatile uint8_t ucaServerIP[3][16]; /* 服务器1/2/3的IP地址 */			
    volatile uint16_t usServerPort[3];   /* 服务器1/2/3的端口号 */	
    /* 本地 */
    volatile uint8_t ucaLocalIP[16];     /* 本地IP地址 */	
    volatile uint8_t ucaLocalMASK[16];   /* 本地子网掩码 */	
    volatile uint8_t ucaLocalGETWAY[16]; /* 本地网关地址 */	
    volatile uint8_t ucaLocalDNS[16];    /* 本地DNS服务器 */	
} WifiConfig_T, *pWifiConfig_T;
extern WifiConfig_T g_tWifiConfig;
extern WifiConfig_T g_tWifiConfigDefault;
#pragma pack()

typedef enum
{
	AT_NO = 0, /* 非AT指令模式 */
	AT_TX,     /* 允许发送AT指令 */
	AT_RX      /* 允许接收AT指令 */
} WIFI_AT_STA_E;

#pragma pack(1)
typedef struct tagWifiSta_T
{    
	__IO WIFI_AT_STA_E eAtTxOrRx;  		
	
	__IO uint8_t bWifiConnected: 1;
	__IO uint8_t bSocket0Connected: 1;
	__IO uint8_t bSocket1Connected: 1;	
	__IO uint8_t bReserved: 5;	
} WifiSta_T, *pWifiSta_T;
extern WifiSta_T g_tWifiSta;
#pragma pack()

	
	
	

/*****************************************************************************

                                  内部配置函数

******************************************************************************/
static void gd_InitWifiHard(void);
static void gd_InitWifiSPI(void);

static int8_t gd_Wifi_WaitResponse(char *_pAckStr, uint16_t _usTimeOut, uint8_t *_pRxBuf, uint16_t *_pRxLen);
static int8_t gd_Wifi_CHECKSTART(void);
static int8_t gd_Wifi_CHECKAT(uint8_t _ucErrTimes);
static int8_t gd_Wifi_CONFIG(uint8_t _ucErrTimes);
static int8_t gd_Wifi_EXAT(uint8_t _ucErrTimes);

/*****************************************************************************

                                  外部调用函数

******************************************************************************/
int8_t gd_InitWifi(void);

#endif /* __GD_BSP_WIFI_ESP32S3_H */

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
