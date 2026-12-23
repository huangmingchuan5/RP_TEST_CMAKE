#ifndef __STMFLASH_H
#define __STMFLASH_H
#include "bsp.h"
//////////////////////////////////////////////////////////////////////////////////
//本程序只供学习使用，未经作者许可，不得用于其它任何用途
//ALIENTEK STM32H7开发板
//STM32内部FLASH读写 驱动代码
//正点原子@ALIENTEK
//技术论坛:www.openedv.com
//创建日期:2017/8/15
//版本：V1.0
//版权所有，盗版必究。
//Copyright(C) 广州市星翼电子科技有限公司 2014-2024
//All rights reserved
//////////////////////////////////////////////////////////////////////////////////

//FLASH起始地址
#define STM32_FLASH_BASE 0x08020000 	//STM32 FLASH的起始地址
#define FLASH_WAITETIME  50000          //FLASH等待超时时间


/* Base address of the Flash sectors */
/*要擦除的起始扇区(包含)及结束扇区(不包含)，如8-12，表示擦除8、9、10、11扇区*/

#define ADDR_FLASH_SECTOR_0_BANK1		((uint32_t)0x08000000) /* Base @ of Sector 0, 128 Kbytes */
#define ADDR_FLASH_SECTOR_1_BANK1		((uint32_t)0x08020000) /* Base @ of Sector 1, 128 Kbytes */
#define ADDR_FLASH_SECTOR_2_BANK1		((uint32_t)0x08040000) /* Base @ of Sector 2, 128 Kbytes */
#define ADDR_FLASH_SECTOR_3_BANK1		((uint32_t)0x08060000) /* Base @ of Sector 3, 128 Kbytes */
#define ADDR_FLASH_SECTOR_4_BANK1		((uint32_t)0x08080000) /* Base @ of Sector 4, 128 Kbytes */
#define ADDR_FLASH_SECTOR_5_BANK1		((uint32_t)0x080A0000) /* Base @ of Sector 5, 128 Kbytes */
#define ADDR_FLASH_SECTOR_6_BANK1		((uint32_t)0x080C0000) /* Base @ of Sector 6, 128 Kbytes */
#define ADDR_FLASH_SECTOR_7_BANK1		((uint32_t)0x080E0000) /* Base @ of Sector 7, 128 Kbytes */

#define ADDR_FLASH_SECTOR_0_BANK2		((uint32_t)0x08100000) /* Base @ of Sector 0, 128 Kbytes */
#define ADDR_FLASH_SECTOR_1_BANK2		((uint32_t)0x08120000) /* Base @ of Sector 1, 128 Kbytes */
#define ADDR_FLASH_SECTOR_2_BANK2		((uint32_t)0x08140000) /* Base @ of Sector 2, 128 Kbytes */
#define ADDR_FLASH_SECTOR_3_BANK2		((uint32_t)0x08160000) /* Base @ of Sector 3, 128 Kbytes */
#define ADDR_FLASH_SECTOR_4_BANK2		((uint32_t)0x08180000) /* Base @ of Sector 4, 128 Kbytes */
#define ADDR_FLASH_SECTOR_5_BANK2		((uint32_t)0x081A0000) /* Base @ of Sector 5, 128 Kbytes */
#define ADDR_FLASH_SECTOR_6_BANK2		((uint32_t)0x081C0000) /* Base @ of Sector 6, 128 Kbytes */
#define ADDR_FLASH_SECTOR_7_BANK2		((uint32_t)0x081E0000) /* Base @ of Sector 7, 128 Kbytes */

#define ADDR_FLASH_BANK1_START			((uint32_t)0x08000000)
#define ADDR_FLASH_BANK1_END			((uint32_t)0x080E0000)
#define ADDR_FLASH_BANK2_START			((uint32_t)0x08100000)
#define ADDR_FLASH_BANK2_END			((uint32_t)0x081E0000)


#define DATA_32                 ((uint32_t)0x1234567)
#define DATA_321                ((uint32_t)0x1234561)
#define DATA_322                ((uint32_t)0x1234562)
#define DATA_323                ((uint32_t)0x1234563)
#define DATA_324                ((uint32_t)0x1234564)

#define FLASH_START_ADDR ADDR_FLASH_SECTOR_1_BANK1
#define FLASH_END_ADDR   ADDR_FLASH_SECTOR_3_BANK1
#define FLASH_START_ADDR_2 ADDR_FLASH_SECTOR_4_BANK1
#define FLASH_END_ADDR_2   ADDR_FLASH_SECTOR_5_BANK1
uint32_t STMFLASH_ReadWord(uint32_t faddr);		  	//读出字
void STMFLASH_Write(uint32_t WriteAddr, uint32_t *pBuffer, uint32_t NumToWrite);		//从指定地址开始写入指定长度的数据
void STMFLASH_Read(uint32_t ReadAddr, uint32_t *pBuffer, uint32_t NumToRead);   		//从指定地址开始读出指定长度的数据
void iap_write_appbin(uint32_t appxaddr, uint8_t *appbuf, uint32_t appsize);
void JumpToBootloader(void);
uint16_t MEM_If_Erase_FS(uint32_t start_Add, uint32_t end_Add);
#endif
