#include "bsp.h"

//读取指定地址的字(32位数据)
//faddr:读地址
//返回值:对应数据.
uint32_t STMFLASH_ReadWord(uint32_t faddr)
{
	return *(__IO uint32_t *)faddr;
}

//获取某个地址所在的flash扇区,仅用于BANK1！！
//addr:flash地址
//返回值:0~11,即addr所在的扇区
uint16_t STMFLASH_GetFlashSector(uint32_t addr)
{
	if(addr < ADDR_FLASH_SECTOR_1_BANK1)return FLASH_SECTOR_0;
	else if(addr < ADDR_FLASH_SECTOR_2_BANK1)return FLASH_SECTOR_1;
	else if(addr < ADDR_FLASH_SECTOR_3_BANK1)return FLASH_SECTOR_2;
	else if(addr < ADDR_FLASH_SECTOR_4_BANK1)return FLASH_SECTOR_3;
	else if(addr < ADDR_FLASH_SECTOR_5_BANK1)return FLASH_SECTOR_4;
	else if(addr < ADDR_FLASH_SECTOR_6_BANK1)return FLASH_SECTOR_5;
	else if(addr < ADDR_FLASH_SECTOR_7_BANK1)return FLASH_SECTOR_6;
	return FLASH_SECTOR_7;
}

//从指定地址开始写入指定长度的数据
//特别注意:因为STM32H7的扇区实在太大,没办法本地保存扇区数据,所以本函数
//         写地址如果非0XFF,那么会先擦除整个扇区且不保存扇区数据.所以
//         写非0XFF的地址,将导致整个扇区数据丢失.建议写之前确保扇区里
//         没有重要数据,最好是整个扇区先擦除了,然后慢慢往后写.
//该函数对OTP区域也有效!可以用来写OTP区!
//OTP区域地址范围:0X1FF0F000~0X1FF0F41F
//WriteAddr:起始地址(此地址必须为4的倍数!!)
//pBuffer:数据指针
//NumToWrite:字(32位)数(就是要写入的32位数据的个数.)
void STMFLASH_Write(uint32_t WriteAddr, uint32_t *pBuffer, uint32_t NumToWrite)
{
	FLASH_EraseInitTypeDef FlashEraseInit;
	HAL_StatusTypeDef FlashStatus = HAL_OK;
	uint32_t SectorError = 0;
	uint32_t addrx = 0;
	uint32_t endaddr = 0;
	if(WriteAddr < STM32_FLASH_BASE || WriteAddr % 4)return;  //非法地址

	HAL_FLASH_Unlock();             //解锁
	addrx = WriteAddr;              //写入的起始地址
	endaddr = WriteAddr + NumToWrite * 4; //写入的结束地址

	if(addrx < 0X1FF00000)
	{
		while(addrx < endaddr)      //扫清一切障碍.(对非FFFFFFFF的地方,先擦除)
		{
			if(STMFLASH_ReadWord(addrx) != 0XFFFFFFFF)  //有非0XFFFFFFFF的地方,要擦除这个扇区
			{
				FlashEraseInit.TypeErase = FLASH_TYPEERASE_SECTORS;     //擦除类型，扇区擦除
				FlashEraseInit.Sector = STMFLASH_GetFlashSector(addrx); //要擦除的扇区
				FlashEraseInit.Banks = FLASH_BANK_2;                    //操作BANK1
				FlashEraseInit.NbSectors = 1;                           //一次只擦除一个扇区
				FlashEraseInit.VoltageRange = FLASH_VOLTAGE_RANGE_3;    //电压范围，VCC=2.7~3.6V之间!!
				if(HAL_FLASHEx_Erase(&FlashEraseInit, &SectorError) != HAL_OK)
				{
					break;//发生错误了
				}
				//SCB_CleanInvalidateDCache();                            //清除无效的D-Cache
			}
			else addrx += 4;
			FLASH_WaitForLastOperation(FLASH_WAITETIME, FLASH_BANK_2);   //等待上次操作完成
		}
	}
	FlashStatus = FLASH_WaitForLastOperation(FLASH_WAITETIME, FLASH_BANK_2);    //等待上次操作完成
	if(FlashStatus == HAL_OK)
	{
		while(WriteAddr < endaddr)  //写数据
		{
			if(HAL_FLASH_Program(FLASH_TYPEPROGRAM_FLASHWORD, WriteAddr, (uint64_t)pBuffer) != HAL_OK)  //写入数据
			{
				break;  //写入异常
			}
			WriteAddr += 32;
			pBuffer += 8;
		}
	}
	HAL_FLASH_Lock();           //上锁
}

//从指定地址开始读出指定长度的数据
//ReadAddr:起始地址
//pBuffer:数据指针
//NumToRead:字(32位)数
void STMFLASH_Read(uint32_t ReadAddr, uint32_t *pBuffer, uint32_t NumToRead)
{
	uint32_t i;
	for(i = 0; i < NumToRead; i++)
	{
		pBuffer[i] = STMFLASH_ReadWord(ReadAddr); //读取4个字节.
		ReadAddr += 4; //偏移4个字节.
	}
}

uint32_t iapbuf[512];   //2K字节缓存
void iap_write_appbin(uint32_t appxaddr, uint8_t *appbuf, uint32_t appsize)
{
	uint32_t t;
	uint16_t i = 0;
	uint32_t temp;
	uint32_t fwaddr = appxaddr; //当前写入的地址
	uint8_t *dfu = appbuf;
	for(t = 0; t < appsize; t += 4)
	{
		temp = (uint32_t)dfu[3] << 24;
		temp |= (uint32_t)dfu[2] << 16;
		temp |= (uint32_t)dfu[1] << 8;
		temp |= (uint32_t)dfu[0];
		dfu += 4; //偏移4个字节
		iapbuf[i++] = temp;
		if(i == 512)
		{
			i = 0;
			STMFLASH_Write(fwaddr, iapbuf, 512);
			fwaddr += 2048; //偏移2048  512*4=2048
		}
	}
	if(i)STMFLASH_Write(fwaddr, iapbuf, i);  //将最后的一些内容字节写进去.
}


/*
******************************************************************************************************
*    函 数 名: JumpToBootloader
*    功能说明: 跳转到系统BootLoader
*    形    参: 无
*    返 回 值: 无
******************************************************************************************************
*/
void JumpToBootloader(void)
{
	uint32_t i = 0;
	void (*SysMemBootJump)(void);        /* 声明一个函数指针 */
	__IO uint32_t BootAddr = 0x8020000; /* STM32H7的系统BootLoader地址 */

	/* 关闭全局中断 */
	__set_PRIMASK(1);

	/* 关闭滴答定时器，复位到默认值 */
	SysTick->CTRL = 0;
	SysTick->LOAD = 0;
	SysTick->VAL = 0;

	/* 设置所有时钟到默认状态，使用HSI时钟 */
	HAL_RCC_DeInit();

	/* 关闭所有中断，清除所有中断挂起标志 */
	for(i = 0; i < 8; i++)
	{
		NVIC->ICER[i] = 0xFFFFFFFF;
		NVIC->ICPR[i] = 0xFFFFFFFF;
	}
	/* 使能全局中断 */
	__set_PRIMASK(0);

	/* 跳转到系统BootLoader，首地址是MSP，地址+4是复位中断服务程序地址 */
	SysMemBootJump = (void (*)(void))(*((uint32_t *)(BootAddr + 4)));

	/* 设置主堆栈指针 */
	__set_MSP(*(uint32_t *)BootAddr);

	/* 在RTOS工程，这条语句很重要，设置为特权级模式，使用MSP指针 */
	__set_CONTROL(0);

	/* 跳转到系统BootLoader */
	SysMemBootJump();

	/* 跳转成功的话，不会执行到这里，用户可以在这里添加代码 */
	while(1)
	{
//      send_data(8,send_d[2]);
		NVIC_SystemReset();
	}
}

uint32_t GetSector(uint32_t addr)
{
	if(addr < ADDR_FLASH_SECTOR_1_BANK1)return FLASH_SECTOR_0;
	else if(addr < ADDR_FLASH_SECTOR_2_BANK1)return FLASH_SECTOR_1;
	else if(addr < ADDR_FLASH_SECTOR_3_BANK1)return FLASH_SECTOR_2;
	else if(addr < ADDR_FLASH_SECTOR_4_BANK1)return FLASH_SECTOR_3;
	else if(addr < ADDR_FLASH_SECTOR_5_BANK1)return FLASH_SECTOR_4;
	else if(addr < ADDR_FLASH_SECTOR_6_BANK1)return FLASH_SECTOR_5;
	else if(addr < ADDR_FLASH_SECTOR_7_BANK1)return FLASH_SECTOR_6;
	else if(addr < ADDR_FLASH_SECTOR_0_BANK2)return FLASH_SECTOR_7;
	else if(addr < ADDR_FLASH_SECTOR_1_BANK2)return FLASH_SECTOR_0;
	else if(addr < ADDR_FLASH_SECTOR_2_BANK2)return FLASH_SECTOR_1;
	else if(addr < ADDR_FLASH_SECTOR_3_BANK2)return FLASH_SECTOR_2;
	else if(addr < ADDR_FLASH_SECTOR_4_BANK2)return FLASH_SECTOR_3;
	else if(addr < ADDR_FLASH_SECTOR_5_BANK2)return FLASH_SECTOR_4;
	else if(addr < ADDR_FLASH_SECTOR_6_BANK2)return FLASH_SECTOR_5;
	else if(addr < ADDR_FLASH_SECTOR_7_BANK2)return FLASH_SECTOR_6;
	return FLASH_SECTOR_7;

}

uint8_t HAL_FLASH_GetFlashBank(uint32_t addr)
{
	if(addr >= ADDR_FLASH_BANK1_START && addr <= ADDR_FLASH_BANK1_END)
		return FLASH_BANK_1;
	else if(addr >= ADDR_FLASH_BANK2_START && addr <= ADDR_FLASH_BANK2_END)
		return FLASH_BANK_2;
	else
		return 0;
}
uint16_t MEM_If_Erase_FS(uint32_t start_Add, uint32_t end_Add)
{
	/* USER CODE BEGIN 3 */
	uint32_t UserStartSector = 0;
	uint8_t flash_bank = 0;
	uint32_t SectorError = 0;
	FLASH_EraseInitTypeDef pEraseInit;
	HAL_FLASH_Unlock();
	/* Unlock the Flash to enable the flash control register access *************/
	__HAL_FLASH_CLEAR_FLAG_BANK1(FLASH_FLAG_EOP_BANK1 | FLASH_FLAG_OPERR_BANK1 | FLASH_FLAG_WRPERR_BANK1 | FLASH_FLAG_PGSERR_BANK1);
	__HAL_FLASH_CLEAR_FLAG_BANK2(FLASH_FLAG_EOP_BANK2 | FLASH_FLAG_OPERR_BANK2 | FLASH_FLAG_WRPERR_BANK2 | FLASH_FLAG_PGSERR_BANK2);
	/* Get the sector where start the user flash area */
	UserStartSector = GetSector(start_Add);
	flash_bank = HAL_FLASH_GetFlashBank(start_Add);

	pEraseInit.TypeErase = TYPEERASE_SECTORS;
	pEraseInit.Sector = UserStartSector;
	pEraseInit.NbSectors = 1;
	pEraseInit.Banks = flash_bank;
//    pEraseInit.NbSectors = GetSector(end_Add)-UserStartSector+1;
	pEraseInit.VoltageRange = FLASH_VOLTAGE_RANGE_3;

	if(HAL_FLASHEx_Erase(&pEraseInit, &SectorError) != HAL_OK)
	{
		/* Error occurred while page erase */
		printf("擦除出错\r\n");
		return (1);
	}
	printf("\r\n[message]--> MEM_If_Erase_FS --> start_Add:%6X,end_Add:%6X,Sector erase succeeded.\r\n", start_Add, end_Add);
	HAL_FLASH_Lock();
	SCB_CleanInvalidateDCache();
	return (HAL_OK);
}
