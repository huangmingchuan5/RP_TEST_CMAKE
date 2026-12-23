/*
*********************************************************************************************************
*
*   模块名称 : SD存储卡应用任务
*   文件名称 : gd_app_sd.c
*   版    本 : V1.0
*   说    明 : 无
*
*   修改记录 :
*       版本号  日期         作者        说明
*       V1.0    2023-10-25 gongdivip   正式发布
*       V1.1
*
*   Copyright (C), 2022-2033
*
*********************************************************************************************************
*/
#include "gd_app_sd.h"

/* 仅允许本文件内调用的函数声明 */
static void DispMenu(void);
static void CreateNewFile(void);
static void CreateDir(void);
static void DeleteDirFile(void);
static void WriteFileTest(void);

/* 给FileX开的动态内存 */
ALIGN_32BYTES(uint32_t media_memory[5 * 1024]);
ALIGN_32BYTES(char FsReadBuf[1024]);

/* FileX相关变量 */
FX_MEDIA     sdio_disk;
FX_FILE      fx_file;
CHAR entry_name[FX_MAX_LONG_NAME_LEN];
extern VOID  fx_stm32_sd_driver(FX_MEDIA *media_ptr);

/*
*********************************************************************************************************
*	函 数 名: ViewRootDir
*	功能说明: 显示SD卡根目录下的文件名
*	形    参：无
*	返 回 值: 无
*********************************************************************************************************
*/
extern SD_HandleTypeDef uSdHandle;
void ViewRootDir(void)
{
	UINT status;
	UINT attributes;
	ULONG size;
	UINT year;
	UINT month;
	UINT day;
	UINT hour;
	UINT minute;
	UINT second;
	UINT cnt;
	ULONG64 available_bytes;


	/* 挂载SD卡 */
	status =  fx_media_open(&sdio_disk, "STM32_SDIO_DISK", fx_stm32_sd_driver, 0, media_memory, sizeof(media_memory));

	if(status != FX_SUCCESS)
	{
		printf("挂载文件系统失败 -- %d\r\n", status);
		return;
	}


	printf("属性        |  文件大小 | 短文件名 | 长文件名\r\n");
	for(cnt = 0; ; cnt++)
	{
		/* 读取目录项，索引会自动下移 */
		status = fx_directory_next_full_entry_find(&sdio_disk,
		         entry_name,
		         &attributes,
		         &size,
		         &year, &month, &day,
		         &hour, &minute, &second);

		if(status != FX_SUCCESS || entry_name[0] == 0)
		{
			break;
		}

		if(entry_name[0] == '.')
		{
			continue;
		}

		/* 判断是文件还是子目录 */
		if(attributes & FX_DIRECTORY)
		{
			printf("目录(0x%.2X)  ", attributes);
		}
		else
		{
			printf("文件(0x%.2X)  ", attributes);
		}

		/* 打印文件大小, 最大4G */
		printf(" %10d", (int)size);

		printf("  %4d-%02d-%02d %02d:%02d:%02d", year, month, day, hour, minute, second);

		printf("  %s \r\n", (char *)entry_name);	/* 长文件名 */
	}

	/* SD卡剩余容量大小 */
	status = fx_media_extended_space_available(&sdio_disk, &available_bytes);

	if(status == FX_SUCCESS)
	{
		printf("SD卡剩余容量大小 -- %lldMB\r\n", available_bytes / 1024 / 1024);
	}

	/* 卸载SD卡 */
	status =  fx_media_close(&sdio_disk);

	if(status != FX_SUCCESS)
	{
		printf("卸载文件系统卸载失败 -- %d\r\n", status);
	}
}

void ReadFile(uint8_t *_path)
{
    UINT status;
    ULONG bw;
	
    /* 打开文件  */
    status =  fx_file_open(&sdio_disk, &fx_file, (CHAR *)_path, FX_OPEN_FOR_READ);

    if (status != FX_SUCCESS)
    {
        printf("打开文件失败\r\n");
    } 

    /* 设置到起始位置读取  */
    status =  fx_file_seek(&fx_file, 0);

    if (status != FX_SUCCESS)
    {
        printf("设置读取位置失败\r\n");       
    }

    /*  */
	TX_MEMSET(FsReadBuf, '\0', sizeof(FsReadBuf));
	
    status =  fx_file_read(&fx_file, FsReadBuf, sizeof(FsReadBuf), &bw);

    printf("%sReadLen = %d\r\n", FsReadBuf, (int)bw);

    if ((status != FX_SUCCESS))
    {
        printf("读取失败\r\n");     
    }    
    
    /* 关闭文件  */
    status =  fx_file_close(&fx_file);

    if (status != FX_SUCCESS)
    {
        printf("关闭文件失败\r\n");    
    }	
	printf("\r\n");
}
/*
*********************************************************************************************************
*	函 数 名: ReadFileData
*	功能说明: 读取文件armfly.txt前128个字符，并打印到串口
*	形    参：无
*	返 回 值: 无
*********************************************************************************************************
*/
void ReadFileData(void)
{
	UINT status;
	ULONG bw;

	/* 挂载SD卡 */
	status =  fx_media_open(&sdio_disk, "STM32_SDIO_DISK", fx_stm32_sd_driver, 0, media_memory, sizeof(media_memory));

	if(status != FX_SUCCESS)
	{
		printf("挂载文件系统失败 -- %d\r\n", status);
		return;
	}

	ReadFile((uint8_t *)"config/Device.csv");
	ReadFile((uint8_t *)"config/Analog.csv");
	ReadFile((uint8_t *)"config/BCOM1.csv");
	ReadFile((uint8_t *)"config/BCOM2.csv");
	ReadFile((uint8_t *)"config/BCOM3.csv");
	ReadFile((uint8_t *)"config/Ethernet.csv");
	ReadFile((uint8_t *)"config/WiFi.csv");

	/* 卸载SD卡 */
	status =  fx_media_close(&sdio_disk);

	if(status != FX_SUCCESS)
	{
		printf("卸载文件系统卸载失败 -- %d\r\n", status);
	}
}


/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
