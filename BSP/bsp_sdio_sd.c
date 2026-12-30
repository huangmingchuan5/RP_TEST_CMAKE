/**
 * @file    bsp_sdio_sd.c
 * @brief   SD 卡底层驱动（STM32L431VCTx / SDMMC1），由安富莱 bsp_sdio_sd.c 模板适配
 *
 * 适配点（相对模板）：
 *   - stm32h7xx_hal.h -> includes.h（stm32l4xx_hal.h）
 *   - GPIO_AF12_SDIO1 -> GPIO_AF12_SDMMC1
 *   - L4 的 SD_InitTypeDef 增加 ClockBypass 字段
 *   - SDMMC1 内核时钟源显式配置为 HSI48（48MHz），否则 HAL_RCCEx_GetPeriphCLKFreq 为 0
 *   - L431 无 1.8V Transceiver 回调，去掉 HAL_SD_DriveTransciver_1_8V_Callback 覆盖
 *   - 卡检测脚按原理图改为 PC7/SD_DETECT（内部上拉，低电平=插卡）
 *   - 末尾追加 FileX 驱动回调 fx_stm32_sd_driver()
 *
 * 引脚：PC8=D0，PC9=D1，PC10=D2，PC11=D3，PC12=CK，PD2=CMD（AF12），PC7=SD_DETECT
 */
#include "includes.h"

/* 插卡时卡座 DET 开关对地闭合，PC7 被拉低；拔卡时由内部上拉拉高 */
#define SD_IS_INSERTED()    ((SD_DETECT_GPIO_PORT->IDR & SD_DETECT_PIN) == 0u)

SD_HandleTypeDef uSdHandle;

/**
  * @brief  Initializes the SD card device.
  * @retval SD status
  */
uint8_t BSP_SD_Init(void)
{
    uint8_t sd_state = MSD_OK;
    GPIO_InitTypeDef gpio_init = {0};

    /* uSD device interface configuration */
    uSdHandle.Instance = SDMMC1;

    uSdHandle.Init.ClockDiv            = 2;
    uSdHandle.Init.ClockPowerSave      = SDMMC_CLOCK_POWER_SAVE_DISABLE;
    uSdHandle.Init.ClockEdge           = SDMMC_CLOCK_EDGE_RISING;
    uSdHandle.Init.ClockBypass         = SDMMC_CLOCK_BYPASS_DISABLE;
    uSdHandle.Init.HardwareFlowControl = SDMMC_HARDWARE_FLOW_CONTROL_ENABLE;
    uSdHandle.Init.BusWide             = SDMMC_BUS_WIDE_4B;

    /* 卡检测引脚 PC7：输入 + 内部上拉（外部仅串 R305 10k，无上拉） */
    __HAL_RCC_GPIOC_CLK_ENABLE();
    gpio_init.Pin  = SD_DETECT_PIN;
    gpio_init.Mode = GPIO_MODE_INPUT;
    gpio_init.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(SD_DETECT_GPIO_PORT, &gpio_init);

    /* 检测脚极性未实测前不拦截初始化，由上层用 BSP_SD_IsDetected() 自行判断 */
    (void)BSP_SD_IsDetected();

    /* Msp SD initialization */
    BSP_SD_MspInit(&uSdHandle, NULL);

    /* HAL SD initialization */
    if (HAL_SD_Init(&uSdHandle) != HAL_OK)
    {
        sd_state = MSD_ERROR;
    }

    return sd_state;
}

/**
  * @brief  DeInitializes the SD card device.
  * @retval SD status
  */
uint8_t BSP_SD_DeInit(void)
{
    uint8_t sd_state = MSD_OK;

    uSdHandle.Instance = SDMMC1;

    /* HAL SD deinitialization */
    if (HAL_SD_DeInit(&uSdHandle) != HAL_OK)
    {
        sd_state = MSD_ERROR;
    }

    /* Msp SD deinitialization */
    uSdHandle.Instance = SDMMC1;
    BSP_SD_MspDeInit(&uSdHandle, NULL);

    return sd_state;
}

/**
  * @brief  Configures Interrupt mode for SD1 detection pin.
  * @retval Returns 0
  */
uint8_t BSP_SD_ITConfig(void)
{
    return 0;
}

/**
 * @brief  Detects if SD card is correctly plugged in the memory slot or not.
 * @retval Returns if SD is detected or not
 */
uint8_t BSP_SD_IsDetected(void)
{
    __IO uint8_t status = SD_PRESENT;

    /* Check SD card detect pin */
    if (SD_IS_INSERTED())
    {
        status = SD_PRESENT;
    }
    else
    {
        status = SD_NOT_PRESENT;
    }

    return status;
}

/**
  * @brief  Reads block(s) from a specified address in an SD card, in polling mode.
  * @param  pData: Pointer to the buffer that will contain the data to transmit
  * @param  ReadAddr: Address from where data is to be read
  * @param  NumOfBlocks: Number of SD blocks to read
  * @param  Timeout: Timeout for read operation
  * @retval SD status
  */
uint8_t BSP_SD_ReadBlocks(uint32_t *pData, uint32_t ReadAddr,
                          uint32_t NumOfBlocks, uint32_t Timeout)
{
    if (HAL_SD_ReadBlocks(&uSdHandle, (uint8_t *)pData, ReadAddr,
                          NumOfBlocks, Timeout) == HAL_OK)
    {
        return MSD_OK;
    }
    else
    {
        return MSD_ERROR;
    }
}

/**
  * @brief  Writes block(s) to a specified address in an SD card, in polling mode.
  * @param  pData: Pointer to the buffer that will contain the data to transmit
  * @param  WriteAddr: Address from where data is to be written
  * @param  NumOfBlocks: Number of SD blocks to write
  * @param  Timeout: Timeout for write operation
  * @retval SD status
  */
uint8_t BSP_SD_WriteBlocks(uint32_t *pData, uint32_t WriteAddr,
                           uint32_t NumOfBlocks, uint32_t Timeout)
{
    if (HAL_SD_WriteBlocks(&uSdHandle, (uint8_t *)pData, WriteAddr,
                           NumOfBlocks, Timeout) == HAL_OK)
    {
        return MSD_OK;
    }
    else
    {
        return MSD_ERROR;
    }
}

/**
  * @brief  Reads block(s) from a specified address in an SD card, in DMA mode.
  * @param  pData: Pointer to the buffer that will contain the data to transmit
  * @param  ReadAddr: Address from where data is to be read
  * @param  NumOfBlocks: Number of SD blocks to read
  * @retval SD status
  */
uint8_t BSP_SD_ReadBlocks_DMA(uint32_t *pData, uint32_t ReadAddr,
                              uint32_t NumOfBlocks)
{
    if (HAL_SD_ReadBlocks_DMA(&uSdHandle, (uint8_t *)pData, ReadAddr,
                              NumOfBlocks) == HAL_OK)
    {
        return MSD_OK;
    }
    else
    {
        return MSD_ERROR;
    }
}

/**
  * @brief  Writes block(s) to a specified address in an SD card, in DMA mode.
  * @param  pData: Pointer to the buffer that will contain the data to transmit
  * @param  WriteAddr: Address from where data is to be written
  * @param  NumOfBlocks: Number of SD blocks to write
  * @retval SD status
  */
uint8_t BSP_SD_WriteBlocks_DMA(uint32_t *pData, uint32_t WriteAddr,
                               uint32_t NumOfBlocks)
{
    if (HAL_SD_WriteBlocks_DMA(&uSdHandle, (uint8_t *)pData, WriteAddr,
                               NumOfBlocks) == HAL_OK)
    {
        return MSD_OK;
    }
    else
    {
        return MSD_ERROR;
    }
}

/**
  * @brief  Erases the specified memory area of the given SD card.
  * @param  StartAddr: Start block address
  * @param  EndAddr: End block address
  * @retval SD status
  */
uint8_t BSP_SD_Erase(uint32_t StartAddr, uint32_t EndAddr)
{
    if (HAL_SD_Erase(&uSdHandle, StartAddr, EndAddr) == HAL_OK)
    {
        return MSD_OK;
    }
    else
    {
        return MSD_ERROR;
    }
}

/**
  * @brief  Initializes the SD MSP.
  * @param  hsd: SD handle
  * @param  Params: Pointer to void
  * @retval None
  */
__weak void BSP_SD_MspInit(SD_HandleTypeDef *hsd, void *Params)
{
    GPIO_InitTypeDef gpio_init_structure;
    RCC_OscInitTypeDef osc_init = {0};

    (void)hsd;
    (void)Params;

    /* SDMMC1 内核时钟源：HSI48（48MHz） */
    osc_init.OscillatorType = RCC_OSCILLATORTYPE_HSI48;
    osc_init.HSI48State     = RCC_HSI48_ON;
    (void)HAL_RCC_OscConfig(&osc_init);
    __HAL_RCC_SDMMC1_CONFIG(RCC_SDMMC1CLKSOURCE_HSI48);

    /* Enable SDMMC1 clock */
    __HAL_RCC_SDMMC1_CLK_ENABLE();

    /* Enable GPIOs clock */
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();

    gpio_init_structure.Mode      = GPIO_MODE_AF_PP;
    gpio_init_structure.Pull      = GPIO_NOPULL;
    gpio_init_structure.Speed     = GPIO_SPEED_FREQ_HIGH;
    gpio_init_structure.Alternate = GPIO_AF12_SDMMC1;

    /* D0(PC8), D1(PC9), D2(PC10), D3(PC11), CK(PC12) */
    gpio_init_structure.Pin = GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 |
                              GPIO_PIN_11 | GPIO_PIN_12;
    HAL_GPIO_Init(GPIOC, &gpio_init_structure);

    /* CMD(PD2) */
    gpio_init_structure.Pin = GPIO_PIN_2;
    HAL_GPIO_Init(GPIOD, &gpio_init_structure);

    __HAL_RCC_SDMMC1_FORCE_RESET();
    __HAL_RCC_SDMMC1_RELEASE_RESET();

    /* NVIC configuration for SDMMC interrupts */
    HAL_NVIC_SetPriority(SDMMC1_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(SDMMC1_IRQn);
}

/**
  * @brief  DeInitializes the SD MSP.
  * @param  hsd: SD handle
  * @param  Params: Pointer to void
  * @retval None
  */
__weak void BSP_SD_MspDeInit(SD_HandleTypeDef *hsd, void *Params)
{
    (void)hsd;
    (void)Params;

    /* Disable NVIC for SDMMC interrupts */
    HAL_NVIC_DisableIRQ(SDMMC1_IRQn);

    /* Disable SDMMC1 clock */
    __HAL_RCC_SDMMC1_CLK_DISABLE();
}

/**
  * @brief  Gets the current SD card data status.
  * @retval Data transfer state.
  */
uint8_t BSP_SD_GetCardState(void)
{
    return (HAL_SD_GetCardState(&uSdHandle) == HAL_SD_CARD_TRANSFER)
           ? SD_TRANSFER_OK : SD_TRANSFER_BUSY;
}

/**
  * @brief  Get SD information about specific SD card.
  * @param  CardInfo: Pointer to HAL_SD_CardInfoTypeDef structure
  * @retval None
  */
void BSP_SD_GetCardInfo(BSP_SD_CardInfo *CardInfo)
{
    HAL_SD_GetCardInfo(&uSdHandle, CardInfo);
}

__weak void BSP_SD_AbortCallback(void)
{
}

__weak void BSP_SD_WriteCpltCallback(void)
{
}

__weak void BSP_SD_ReadCpltCallback(void)
{
}

__weak void BSP_SD_ErrorCallback(void)
{
}

__weak void BSP_SD_DriveTransciver_1_8V_Callback(FlagStatus status)
{
    (void)status;
}

/**
  * @brief SD Abort callbacks
  * @param hsd: SD handle
  * @retval None
  */
void HAL_SD_AbortCallback(SD_HandleTypeDef *hsd)
{
    (void)hsd;
    BSP_SD_AbortCallback();
}

/**
  * @brief Tx Transfer completed callbacks
  * @param hsd: SD handle
  * @retval None
  */
void HAL_SD_TxCpltCallback(SD_HandleTypeDef *hsd)
{
    (void)hsd;
    BSP_SD_WriteCpltCallback();
}

/**
  * @brief Rx Transfer completed callbacks
  * @param hsd: SD handle
  * @retval None
  */
void HAL_SD_RxCpltCallback(SD_HandleTypeDef *hsd)
{
    (void)hsd;
    BSP_SD_ReadCpltCallback();
}

/**
  * @brief Error callbacks
  * @param hsd: SD handle
  * @retval None
  */
void HAL_SD_ErrorCallback(SD_HandleTypeDef *hsd)
{
    (void)hsd;
    BSP_SD_ErrorCallback();
}

/*
*********************************************************************************************************
*	函 数 名: SDMMC1_IRQHandler
*	功能说明: SDMMC1 中断（DMA/中断模式读写时由 HAL 回调）
*********************************************************************************************************
*/
void SDMMC1_IRQHandler(void)
{
    HAL_SD_IRQHandler(&uSdHandle);
}

/*
*********************************************************************************************************
*	函 数 名: fx_stm32_sd_driver
*	功能说明: FileX 驱动回调，把 FileX 的扇区读写请求转成 BSP_SD_ReadBlocks/WriteBlocks
*	形    参: media_ptr
*	返 回 值: 无（结果写回 media_ptr->fx_media_driver_status）
*********************************************************************************************************
*/
#define FX_SD_TIMEOUT_MS    1000u

/* 等待 SD 卡回到可传输状态，带超时，避免卡异常时死等 */
static UINT fx_sd_wait_ready(void)
{
    uint32_t start = HAL_GetTick();

    while (BSP_SD_GetCardState() != SD_TRANSFER_OK)
    {
        if ((HAL_GetTick() - start) >= FX_SD_TIMEOUT_MS)
        {
            return FX_IO_ERROR;
        }
    }
    return FX_SUCCESS;
}

VOID fx_stm32_sd_driver(FX_MEDIA *media_ptr)
{
    UINT status = FX_SUCCESS;
    static uint8_t sd_inited = 0U;

    switch (media_ptr->fx_media_driver_request)
    {
        case FX_DRIVER_BOOT_READ:
        case FX_DRIVER_READ:
            if (BSP_SD_ReadBlocks((uint32_t *)media_ptr->fx_media_driver_buffer,
                                  (uint32_t)media_ptr->fx_media_driver_logical_sector,
                                  (uint32_t)media_ptr->fx_media_driver_sectors,
                                  FX_SD_TIMEOUT_MS) == MSD_OK)
            {
                status = fx_sd_wait_ready();
            }
            else
            {
                status = FX_IO_ERROR;
            }
            break;

        case FX_DRIVER_BOOT_WRITE:
        case FX_DRIVER_WRITE:
            if (BSP_SD_WriteBlocks((uint32_t *)media_ptr->fx_media_driver_buffer,
                                   (uint32_t)media_ptr->fx_media_driver_logical_sector,
                                   (uint32_t)media_ptr->fx_media_driver_sectors,
                                   FX_SD_TIMEOUT_MS) == MSD_OK)
            {
                status = fx_sd_wait_ready();
            }
            else
            {
                status = FX_IO_ERROR;
            }
            break;

        case FX_DRIVER_INIT:
            /* 若上层未先初始化 SDMMC，则在此兜底初始化一次 */
            if (sd_inited == 0U)
            {
                if (BSP_SD_Init() == MSD_OK)
                {
                    sd_inited = 1U;
                    status = FX_SUCCESS;
                }
                else
                {
                    status = FX_IO_ERROR;
                }
            }
            else
            {
                status = FX_SUCCESS;
            }
            break;

        case FX_DRIVER_UNINIT:
        case FX_DRIVER_FLUSH:
        case FX_DRIVER_ABORT:
        default:
            status = FX_SUCCESS;
            break;
    }

    media_ptr->fx_media_driver_status = status;
}
