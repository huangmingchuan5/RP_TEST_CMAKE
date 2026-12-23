/*
*********************************************************************************************************
*
*   模块名称 : ThreadX + FileX + NetXDUO 综合测试 (STM32L431VCTx)
*   文件名称 : main.c
*   版    本 : V0.1.0
*
*   结构说明：
*       main()               : 板级初始化(System_Init) + LED/KEY GPIO -> tx_kernel_enter()
*       tx_application_define: ThreadX 应用定义入口 -> FileX / NetXDUO 系统初始化
*                              -> 创建网络包池 -> 创建启动任务 AppTaskStart
*       AppTaskStart         : 运行 FileX(RAM 盘) 自测、NetXDUO(回环 UDP) 自测，
*                              然后进入 LED/按键主循环
*
*********************************************************************************************************
*/

#include "board_init.h"
#include "BSP_LED.h"
#include "BSP_KEY.h"
#include "bsp_uart.h"
#include "bsp_ee.h"
#include <stdio.h>
#include <string.h>

#include "tx_api.h"
#include "nx_api.h"
#include "fx_api.h"

/* FileX 自带的通用 RAM 盘驱动（在 Filex/common/src/fx_ram_driver.c 中实现） */
extern VOID _fx_ram_driver(FX_MEDIA *media_ptr);

/*
*********************************************************************************************************
*                                 任务优先级，数值越小优先级越高
*********************************************************************************************************
*/
#define APP_CFG_TASK_START_PRIO             5u      /* 启动任务：比内部 IP 线程(2)低，避免忙等抢占网络线程 */

/* NetXDUO 内部 IP 线程优先级与栈 */
#define APP_CFG_NET_IP_THREAD_PRIO          2u

/*
*********************************************************************************************************
*                                    任务栈大小，单位字节
*********************************************************************************************************
*/
#define APP_CFG_TASK_START_STK_SIZE         4096u
#define APP_CFG_NET_IP_STK_SIZE             4096u

/*
*********************************************************************************************************
*                                            任务定义变量
*********************************************************************************************************
*/
static TX_THREAD AppTaskStartTCB;
static uint64_t  AppTaskStartStk[APP_CFG_TASK_START_STK_SIZE / 8];

/* 任务函数原型 */
static void AppTaskStart(ULONG thread_input);

/*
*********************************************************************************************************
*                                      FileX 测试资源
*********************************************************************************************************
*/
/* 32 个扇区 * 512B = 16KB RAM 盘，放到 16KB SRAM2 (0x10000000) 不占主 RAM */
#define FX_RAMDISK_SECTORS      32u
#define FX_SECTOR_SIZE          512u
static uint8_t  g_ram_disk[FX_RAMDISK_SECTORS * FX_SECTOR_SIZE] __attribute__((section(".sram2")));
static uint64_t g_fx_cache[FX_SECTOR_SIZE / 8];    /* FileX 扇区缓存(512B, 8字节对齐) */

static FX_MEDIA g_ram_fx;
static FX_FILE  g_fx_file;

/*
*********************************************************************************************************
*                                      NetXDUO 测试资源
*********************************************************************************************************
*/
#define NET_LOCAL_IP            IP_ADDRESS(192, 168, 1, 100)   /* 发往本机 IP 自动走内部回环 */
#define NET_UDP_TEST_PORT       12345u
#define NET_IP_POOL_MEM_SIZE    (8u * 1024u)                   /* 包池内存 8KB */

static NX_IP             g_net_ip;
static NX_UDP_SOCKET     g_sock;
static NX_PACKET_POOL    g_ip_packet_pool;
static uint64_t          g_ip_pool_mem[NET_IP_POOL_MEM_SIZE / 8]; /* 8 字节对齐 */
static uint64_t          g_nx_ip_stack[APP_CFG_NET_IP_STK_SIZE / 8];

/* 测试统计（可在调试器里直接看这几个变量） */
volatile uint32_t g_tx_boot_flag    = 0;
volatile uint32_t g_filex_test_pass = 0;
volatile uint32_t g_netx_test_pass  = 0;
volatile uint32_t g_key_press_cnt   = 0;

/* NetXDUO 网络驱动占位（本机 IP 回环不会调用真实网卡发送，后续接 W5500/ENC28J60 时替换它） */
static void App_Net_Placeholder_Driver(NX_IP_DRIVER *driver_req_ptr)
{
    switch (driver_req_ptr->nx_ip_driver_command)
    {
        case NX_LINK_INITIALIZE:
        case NX_LINK_ENABLE:
        case NX_LINK_INTERFACE_ATTACH:
        case NX_LINK_RX_ENABLE:
            driver_req_ptr->nx_ip_driver_status = NX_SUCCESS;
            break;

        case NX_LINK_DISABLE:
        case NX_LINK_UNINITIALIZE:
        case NX_LINK_INTERFACE_DETACH:
        case NX_LINK_RX_DISABLE:
        case NX_LINK_DEFERRED_PROCESSING:
        case NX_LINK_ARP_SEND:
        default:
            driver_req_ptr->nx_ip_driver_status = NX_SUCCESS;
            break;
    }
}

/* FileX RAM 盘：格式化 -> 打开 -> 建文件 -> 写入 -> 读回校验 */
static uint32_t App_FileX_Test(void)
{
    static const char text[] = "RP_TEST_CMAKE + FileX OK!\r\n";
    char    read_buf[sizeof(text)] = {0};
    ULONG   actual = 0;
    UINT    st;

    /* 1. 格式化 16KB RAM 盘（FAT12） */
    st = fx_media_format(&g_ram_fx, _fx_ram_driver, g_ram_disk,
                         (UCHAR *)g_fx_cache, sizeof(g_fx_cache),
                         "RPTEST",          /* 卷标 */
                         1,                 /* 1 个 FAT */
                         32,                /* 根目录项数 */
                         0,                 /* 隐藏扇区 */
                         FX_RAMDISK_SECTORS,/* 总扇区数 32 */
                         FX_SECTOR_SIZE,    /* 每扇区字节数 512 */
                         1,                 /* 每簇扇区数 1 */
                         1,                 /* 磁头数 */
                         1);                /* 每磁道扇区数 */
    printf("[FileX] fx_media_format status = 0x%02X\r\n", st);
    if (st != FX_SUCCESS)
    {
        return 0u;
    }

    /* 2. 打开介质 */
    st = fx_media_open(&g_ram_fx, "RAMDISK", _fx_ram_driver, g_ram_disk,
                       (VOID *)g_fx_cache, sizeof(g_fx_cache));
    if (st != FX_SUCCESS)
    {
        printf("[FileX] fx_media_open fail 0x%02X\r\n", st);
        return 0u;
    }

    /* 3. 新建文件（首次不存在，允许 ALREADY_CREATED） */
    st = fx_file_create(&g_ram_fx, "RPTEST.TXT");
    if ((st != FX_SUCCESS) && (st != FX_ALREADY_CREATED))
    {
        fx_media_close(&g_ram_fx);
        return 0u;
    }

    /* 4. 写入字符串 */
    st = fx_file_open(&g_ram_fx, &g_fx_file, "RPTEST.TXT", FX_OPEN_FOR_WRITE);
    if (st == FX_SUCCESS)
    {
        st = fx_file_seek(&g_fx_file, 0);
        if (st == FX_SUCCESS)
        {
            st = fx_file_write(&g_fx_file, (VOID *)text, (ULONG)(sizeof(text) - 1u));
        }
        fx_file_close(&g_fx_file);
    }
    if (st != FX_SUCCESS)
    {
        printf("[FileX] write fail 0x%02X\r\n", st);
        fx_media_close(&g_ram_fx);
        return 0u;
    }

    /* 5. 重新打开读取并比较 */
    st = fx_file_open(&g_ram_fx, &g_fx_file, "RPTEST.TXT", FX_OPEN_FOR_READ);
    if (st == FX_SUCCESS)
    {
        st = fx_file_read(&g_fx_file, read_buf, (ULONG)(sizeof(text) - 1u), &actual);
        fx_file_close(&g_fx_file);
    }
    fx_media_close(&g_ram_fx);

    if ((st == FX_SUCCESS) && (actual == (ULONG)(sizeof(text) - 1u)) &&
        (memcmp(read_buf, text, sizeof(text) - 1u) == 0))
    {
        printf("[FileX] PASS: read back '%s' (%lu bytes)\r\n", read_buf, (unsigned long)actual);
        return 1u;
    }

    printf("[FileX] read verify fail st=0x%02X actual=%lu\r\n", st, (unsigned long)actual);
    return 0u;
}

/* NetXDUO 回环 UDP 自测：往本机 IP 端口发包，在本机 socket 上收回来 */
static uint32_t App_NetX_Test(void)
{
    static char  payload[] = "Hello NetXDUO on L431!";
    char         rx_buf[64] = {0};
    ULONG        copied = 0;
    NX_PACKET   *tx_pkt = NULL;
    NX_PACKET   *rx_pkt = NULL;
    UINT         st;

    st = nx_ip_create(&g_net_ip, "L431_IP", NET_LOCAL_IP, 0xFFFFFF00UL,
                      &g_ip_packet_pool, App_Net_Placeholder_Driver,
                      (VOID *)g_nx_ip_stack, sizeof(g_nx_ip_stack),
                      APP_CFG_NET_IP_THREAD_PRIO);
    printf("[NetXDUO] nx_ip_create status = 0x%02X\r\n", st);
    if (st != NX_SUCCESS)
    {
        return 0u;
    }

    nx_udp_enable(&g_net_ip);
    nx_tcp_enable(&g_net_ip);

    /* 创建 UDP socket 并绑定本机端口 */
    st = nx_udp_socket_create(&g_net_ip, &g_sock, "TestSock", NX_IP_NORMAL,
                              NX_FRAGMENT_OKAY, 128, 8);
    if (st != NX_SUCCESS)
    {
        printf("[NetXDUO] socket_create fail 0x%02X\r\n", st);
        return 0u;
    }

    st = nx_udp_socket_bind(&g_sock, NET_UDP_TEST_PORT, TX_TIMER_TICKS_PER_SECOND * 2u);
    if (st != NX_SUCCESS)
    {
        printf("[NetXDUO] bind fail 0x%02X\r\n", st);
        nx_udp_socket_delete(&g_sock);
        return 0u;
    }

    /* 申请包并填充数据 */
    st = nx_packet_allocate(&g_ip_packet_pool, &tx_pkt, NX_UDP_PACKET,
                            TX_TIMER_TICKS_PER_SECOND);
    if (st == NX_SUCCESS)
    {
        st = nx_packet_data_append(tx_pkt, payload, (ULONG)strlen(payload),
                                   &g_ip_packet_pool, TX_TIMER_TICKS_PER_SECOND);
    }

    if (st == NX_SUCCESS)
    {
        st = nx_udp_socket_send(&g_sock, tx_pkt, NET_LOCAL_IP, NET_UDP_TEST_PORT);
    }

    if (st != NX_SUCCESS)
    {
        printf("[NetXDUO] udp send fail 0x%02X\r\n", st);
        if (tx_pkt != NULL) nx_packet_release(tx_pkt);
        nx_udp_socket_unbind(&g_sock);
        nx_udp_socket_delete(&g_sock);
        return 0u;
    }

    /* 回环接收（超时 2s） */
    st = nx_udp_socket_receive(&g_sock, &rx_pkt, 2u * TX_TIMER_TICKS_PER_SECOND);
    if (st == NX_SUCCESS)
    {
        nx_packet_data_retrieve(rx_pkt, rx_buf, &copied);
        nx_packet_release(rx_pkt);
    }

    nx_udp_socket_unbind(&g_sock);
    nx_udp_socket_delete(&g_sock);

    if ((st == NX_SUCCESS) && (copied == strlen(payload)) &&
        (memcmp(rx_buf, payload, strlen(payload)) == 0))
    {
        printf("[NetXDUO] PASS: loopback UDP received %lu bytes ('%s')\r\n",
               (unsigned long)copied, rx_buf);
        return 1u;
    }

    printf("[NetXDUO] loopback verify fail st=0x%02X copied=%lu\r\n", st, (unsigned long)copied);
    return 0u;
}

int main(void)
{
    /* 板级初始化：MPU 无/时钟 80MHz / 电源域 GPIO / 调试串口 USART1(115200) / DWT */
    System_Init();

    /* 已测外设：LED(PA2) / KEY(PA0) */
    LED_GPIO_Config();
    Key_GPIO_Config();

    printf("\r\n[RP_TEST_CMAKE] L431 boot ok, SYSCLK = %lu Hz, build %s %s\r\n",
           (unsigned long)HAL_RCC_GetSysClockFreq(), __DATE__, __TIME__);

    /* 进入 ThreadX 内核（正常不会返回） */
    tx_kernel_enter();

    while (1)
    {
    }
}

/* ThreadX 应用定义：内核启动主循环前调用一次 */
void tx_application_define(void *first_unused_memory)
{
    (void)first_unused_memory;   /* 全部控制块/栈/池均使用静态数组，避免与 newlib 堆冲突 */

    g_tx_boot_flag = 1u;

    /* 初始化 FileX / NetXDUO 全局对象与系统锁 */
    fx_system_initialize();
    nx_system_initialize();

    /* 创建 NetXDUO 默认包池 */
    if (nx_packet_pool_create(&g_ip_packet_pool, "IP Pool",
                              512u, /* 单个包数据负载长度(bytes)，足够放测试包并预留协议头 */
                              (VOID *)g_ip_pool_mem, sizeof(g_ip_pool_mem)) != NX_SUCCESS)
    {
        printf("nx_packet_pool_create failed!\r\n");
    }

    /* 创建启动任务 */
    tx_thread_create(&AppTaskStartTCB, "App Task Start",
                     AppTaskStart, 0,
                     (VOID *)&AppTaskStartStk[0], APP_CFG_TASK_START_STK_SIZE,
                     APP_CFG_TASK_START_PRIO, APP_CFG_TASK_START_PRIO,
                     TX_NO_TIME_SLICE, TX_AUTO_START);
}

static void AppTaskStart(ULONG thread_input)
{
    (void)thread_input;

    /* 1. FileX 测试（失败不阻塞后续功能） */
    g_filex_test_pass = App_FileX_Test();

    /* 2. NetXDUO 回环测试 */
    g_netx_test_pass = App_NetX_Test();

    printf("[App] FileX pass=%lu, NetX pass=%lu. Enter LED/KEY loop.\r\n",
           (unsigned long)g_filex_test_pass, (unsigned long)g_netx_test_pass);

    /* 3. 主循环：按键翻转 LED（之前的测试逻辑） */
    while (1)
    {
        if (Key_Scan(KEY_GPIO_PORT, KEY_PIN) == KEY_ON)
        {
            LED_TOGGLE;
            g_key_press_cnt++;
            printf("[KEY] pressed -> LED toggled (cnt=%lu)\r\n", (unsigned long)g_key_press_cnt);
        }
        tx_thread_sleep(TX_TIMER_TICKS_PER_SECOND / 100u);  /* 10ms 让出 CPU */
    }
}
