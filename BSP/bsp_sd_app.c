/**
 * @file    bsp_sd_app.c
 * @author  残橘子
 * @brief   SD 存储卡应用任务
 *
 */
#include "includes.h"

#define ALIGN_32BYTES   __attribute__((aligned(32)))

/* 给 FileX 开的动态内存 */
ALIGN_32BYTES uint32_t media_memory[1 * 1024];
ALIGN_32BYTES char     FsReadBuf[1024];

/* FileX 相关变量 */
FX_MEDIA sdio_disk;
FX_FILE  fx_file;
CHAR     entry_name[FX_MAX_LONG_NAME_LEN];

/*
*********************************************************************************************************
*	函 数 名: ViewRootDir
*	功能说明: 显示SD卡根目录下的文件名
*	形    参：无
*	返 回 值: 无
*********************************************************************************************************
*/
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
    status = fx_media_open(&sdio_disk, "STM32_SDIO_DISK", fx_stm32_sd_driver,
                           0, media_memory, sizeof(media_memory));
    if (status != FX_SUCCESS)
    {
        printf("挂载文件系统失败 -- %u\r\n", (unsigned)status);
        return;
    }

    printf("属性        |  文件大小 | 短文件名 | 长文件名\r\n");
    for (cnt = 0u; ; cnt++)
    {
        /* 读取目录项，索引会自动下移 */
        status = fx_directory_next_full_entry_find(&sdio_disk,
                 entry_name,
                 &attributes,
                 &size,
                 &year, &month, &day,
                 &hour, &minute, &second);

        if ((status != FX_SUCCESS) || (entry_name[0] == 0))
        {
            break;
        }

        if (entry_name[0] == '.')
        {
            continue;
        }

        /* 判断是文件还是子目录 */
        if (attributes & FX_DIRECTORY)
        {
            printf("目录(0x%.2X)  ", (unsigned)attributes);
        }
        else
        {
            printf("文件(0x%.2X)  ", (unsigned)attributes);
        }

        /* 打印文件大小, 最大4G */
        printf(" %10lu", (unsigned long)size);
        printf("  %4u-%02u-%02u %02u:%02u:%02u",
               (unsigned)year, (unsigned)month, (unsigned)day,
               (unsigned)hour, (unsigned)minute, (unsigned)second);
        printf("  %s \r\n", (char *)entry_name);   /* 长文件名 */
    }

    /* SD卡剩余容量大小 */
    status = fx_media_extended_space_available(&sdio_disk, &available_bytes);
    if (status == FX_SUCCESS)
    {
        printf("SD卡剩余容量大小 -- %luMB\r\n",
               (unsigned long)(available_bytes / 1024u / 1024u));
    }

    /* 卸载SD卡 */
    status = fx_media_close(&sdio_disk);
    if (status != FX_SUCCESS)
    {
        printf("卸载文件系统失败 -- %u\r\n", (unsigned)status);
    }
}

void ReadFile(uint8_t *_path)
{
    UINT status;
    ULONG bw;

    /* 打开文件 */
    status = fx_file_open(&sdio_disk, &fx_file, (CHAR *)_path, FX_OPEN_FOR_READ);
    if (status != FX_SUCCESS)
    {
        printf("打开文件失败 -- %s (%u)\r\n", (char *)_path, (unsigned)status);
        return;
    }

    /* 设置到起始位置读取 */
    status = fx_file_seek(&fx_file, 0);
    if (status != FX_SUCCESS)
    {
        printf("设置读取位置失败\r\n");
        (void)fx_file_close(&fx_file);
        return;
    }

    TX_MEMSET(FsReadBuf, '\0', sizeof(FsReadBuf));

    status = fx_file_read(&fx_file, FsReadBuf, sizeof(FsReadBuf), &bw);
    printf("%sReadLen = %d\r\n", FsReadBuf, (int)bw);
    if (status != FX_SUCCESS)
    {
        printf("读取失败\r\n");
    }

    /* 关闭文件 */
    status = fx_file_close(&fx_file);
    if (status != FX_SUCCESS)
    {
        printf("关闭文件失败\r\n");
    }
    printf("\r\n");
}

/*
*********************************************************************************************************
*	函 数 名: ReadFileData
*	功能说明: 读取 config 目录下配置文件前 1024 字节并打印到串口
*	形    参：无
*	返 回 值: 无
*********************************************************************************************************
*/
void ReadFileData(void)
{
    UINT status;

    /* 挂载SD卡 */
    status = fx_media_open(&sdio_disk, "STM32_SDIO_DISK", fx_stm32_sd_driver,
                           0, media_memory, sizeof(media_memory));
    if (status != FX_SUCCESS)
    {
        printf("挂载文件系统失败 -- %u\r\n", (unsigned)status);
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
    status = fx_media_close(&sdio_disk);
    if (status != FX_SUCCESS)
    {
        printf("卸载文件系统失败 -- %u\r\n", (unsigned)status);
    }
}
