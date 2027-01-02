/**
 * @file    bsp_audio.c
 * @brief   VS1063A-L 播放、差分麦克风录音和上电自检
 *
 * SCI 片选 PA15，SDI 片选 PB9，始终互斥。SPI Mode 0，MSB first。
 * PCLK1=80 MHz，初始化 /64=1.25 MHz，时钟配置完成后 /16=5 MHz。
 * SCI_CLOCKF=0xB000：基准 4.0 倍频 + 允许增加 1.5 倍，满足手册 5.2 推荐值
 * 以及编码模式（手册 11.6.2：4.5 倍频）的要求。
 * 不修改 PB2 和 PE7/PE8。端口由本驱动配置，不依赖 includes.h 的包含顺序。
 */
#include "bsp_audio.h"
#include <string.h>

#define SCI_MODE          0x00u
#define SCI_STATUS        0x01u
#define SCI_CLOCKF        0x03u
#define SCI_WRAM          0x06u
#define SCI_WRAMADDR      0x07u
#define SCI_HDAT0         0x08u
#define SCI_HDAT1         0x09u
#define SCI_VOL           0x0Bu
#define SCI_AICTRL0       0x0Cu
#define SCI_AICTRL1       0x0Du
#define SCI_AICTRL2       0x0Eu
#define SCI_AICTRL3       0x0Fu

#define SM_RESET          0x0004u
#define SM_CANCEL         0x0008u
#define SM_TESTS          0x0020u
#define SM_SDINEW         0x0800u
#define SM_ENCODE         0x1000u
#define AUDIO_CLOCKF      0xB000u  /* SC_MULT=4.0x, SC_ADD=+1.5x，手册 5.2/11.13 */
#define AUDIO_SPI_MS      20u
#define AUDIO_DREQ_MS     500u
#define AUDIO_ENDFILL_ADDR 0x1E06u  /* X 数据区 parametric_x.endFillByte */

typedef enum
{
    AUDIO_OFF, AUDIO_IDLE, AUDIO_PLAY, AUDIO_REC, AUDIO_DRAIN
} AUDIO_State_t;

static SPI_HandleTypeDef s_hspi3;
static AUDIO_State_t s_state;
static uint32_t s_stop_tick;
static uint8_t s_rec_final;          /* 已读 endFillByte 并向其写入 0 */
static uint8_t s_rec_last;           /* 奇数长度录音的最后一个字节 */
static uint8_t s_rec_last_valid;
volatile uint32_t g_audio_diag[6];

static void AUDIO_SelectNone(void)
{
    HAL_GPIO_WritePin(AUDIO_XCS_PORT, AUDIO_XCS_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(AUDIO_XDCS_PORT, AUDIO_XDCS_PIN, GPIO_PIN_SET);
}

void AUDIO_Reset(void)
{
    GPIO_InitTypeDef g = {0};
    __HAL_RCC_GPIOE_CLK_ENABLE();
    HAL_GPIO_WritePin(AUDIO_RST_PORT, AUDIO_RST_PIN, GPIO_PIN_RESET);
    g.Pin   = AUDIO_RST_PIN;
    g.Mode  = GPIO_MODE_OUTPUT_OD;     /* R614 上拉到音频 IOVDD */
    g.Pull  = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(AUDIO_RST_PORT, &g);
    s_state = AUDIO_OFF;
}

static void AUDIO_GPIO_Init(void)
{
    GPIO_InitTypeDef g = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_SPI3_CLK_ENABLE();

    AUDIO_SelectNone();
    g.Pin   = AUDIO_XCS_PIN;
    g.Mode  = GPIO_MODE_OUTPUT_PP;
    g.Pull  = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(AUDIO_XCS_PORT, &g);
    g.Pin = AUDIO_XDCS_PIN;
    HAL_GPIO_Init(AUDIO_XDCS_PORT, &g);

    g.Pin  = AUDIO_DREQ_PIN;
    g.Mode = GPIO_MODE_INPUT;
    g.Pull = GPIO_PULLDOWN;
    HAL_GPIO_Init(AUDIO_DREQ_PORT, &g);

    g.Pin       = AUDIO_SCK_PIN | AUDIO_MISO_PIN | AUDIO_MOSI_PIN;
    g.Mode      = GPIO_MODE_AF_PP;
    g.Pull      = GPIO_NOPULL;
    g.Alternate = AUDIO_SPI_AF;
    HAL_GPIO_Init(GPIOB, &g);
}

static HAL_StatusTypeDef AUDIO_SPI_Init(uint32_t divider)
{
    s_hspi3.Instance               = SPI3;
    s_hspi3.Init.Mode              = SPI_MODE_MASTER;
    s_hspi3.Init.Direction         = SPI_DIRECTION_2LINES;
    s_hspi3.Init.DataSize          = SPI_DATASIZE_8BIT;
    s_hspi3.Init.CLKPolarity       = SPI_POLARITY_LOW;
    s_hspi3.Init.CLKPhase          = SPI_PHASE_1EDGE;
    s_hspi3.Init.NSS               = SPI_NSS_SOFT;
    s_hspi3.Init.BaudRatePrescaler = divider;
    s_hspi3.Init.FirstBit          = SPI_FIRSTBIT_MSB;
    s_hspi3.Init.TIMode            = SPI_TIMODE_DISABLE;
    s_hspi3.Init.CRCCalculation    = SPI_CRCCALCULATION_DISABLE;
    s_hspi3.Init.CRCPolynomial     = 7u;
    s_hspi3.Init.NSSPMode          = SPI_NSS_PULSE_DISABLE;
    return HAL_SPI_Init(&s_hspi3);
}

static HAL_StatusTypeDef AUDIO_WaitDREQ(void)
{
    uint32_t start = HAL_GetTick();
    while (HAL_GPIO_ReadPin(AUDIO_DREQ_PORT, AUDIO_DREQ_PIN) == GPIO_PIN_RESET)
    {
        if ((uint32_t)(HAL_GetTick() - start) >= AUDIO_DREQ_MS)
        {
            g_audio_diag[4]++;
            return HAL_TIMEOUT;
        }
    }
    return HAL_OK;
}

/* SCI 读写均为 4 字节，写入 0x02，读取 0x03，高字节在前。 */
static HAL_StatusTypeDef AUDIO_SCI(uint8_t op, uint8_t reg, uint16_t *value)
{
    if (reg > 0x0Fu || !value || s_state == AUDIO_OFF) { return HAL_ERROR; }
    uint8_t tx[4] = {op, reg, 0xFFu, 0xFFu}, rx[4];
    if (op == 0x02u)
    {
        tx[2] = (uint8_t)(*value >> 8);
        tx[3] = (uint8_t)*value;
    }
    g_audio_diag[2] = reg;
    HAL_StatusTypeDef st = AUDIO_WaitDREQ();
    if (st != HAL_OK) { return st; }
    HAL_GPIO_WritePin(AUDIO_XDCS_PORT, AUDIO_XDCS_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(AUDIO_XCS_PORT, AUDIO_XCS_PIN, GPIO_PIN_RESET);
    st = HAL_SPI_TransmitReceive(&s_hspi3, tx, rx, sizeof(tx), AUDIO_SPI_MS);
    HAL_GPIO_WritePin(AUDIO_XCS_PORT, AUDIO_XCS_PIN, GPIO_PIN_SET);
    g_audio_diag[3] = s_hspi3.ErrorCode;
    if (st == HAL_OK && op == 0x03u) { *value = ((uint16_t)rx[2] << 8) | rx[3]; }
    return st;
}

HAL_StatusTypeDef AUDIO_ReadReg(uint8_t reg, uint16_t *value)
{
    return AUDIO_SCI(0x03u, reg, value);
}

HAL_StatusTypeDef AUDIO_WriteReg(uint8_t reg, uint16_t value)
{
    return AUDIO_SCI(0x02u, reg, &value);
}

HAL_StatusTypeDef AUDIO_SetVolume(uint8_t left, uint8_t right)
{
    if (left == 255u || right == 255u) { return HAL_ERROR; }
    return AUDIO_WriteReg(SCI_VOL, ((uint16_t)left << 8) | right);
}

HAL_StatusTypeDef AUDIO_Init(void)
{
    HAL_StatusTypeDef st;
    uint16_t value;
    AUDIO_Reset();
    g_audio_diag[0] = g_audio_diag[1] = 0u;
    /* UNI 由 main.c 统一控制，PB2 应为输出低。不能在断电时驱动片选。 */
    __HAL_RCC_GPIOB_CLK_ENABLE();
    if ((GPIOB->MODER & (3u << 4)) != (1u << 4) || (GPIOB->ODR & GPIO_PIN_2))
    {
        return HAL_ERROR;
    }
    AUDIO_GPIO_Init();
    __HAL_RCC_SPI3_FORCE_RESET();
    __HAL_RCC_SPI3_RELEASE_RESET();
    st = AUDIO_SPI_Init(SPI_BAUDRATEPRESCALER_64);
    if (st != HAL_OK) { return st; }
    HAL_Delay(5u);
    HAL_GPIO_WritePin(AUDIO_RST_PORT, AUDIO_RST_PIN, GPIO_PIN_SET);
    HAL_Delay(5u);
    s_state = AUDIO_IDLE;
    st = AUDIO_ReadReg(SCI_STATUS, &value);
    if (st != HAL_OK) { goto fail; }
    g_audio_diag[0] = value;
    g_audio_diag[1] = (value >> 4) & 0x0Fu;
    if (g_audio_diag[1] != 6u) { st = HAL_ERROR; goto fail; }
    st = AUDIO_WriteReg(SCI_MODE, SM_SDINEW);
    if (st != HAL_OK) { goto fail; }
    st = AUDIO_WriteReg(SCI_CLOCKF, AUDIO_CLOCKF);
    if (st != HAL_OK) { goto fail; }
    HAL_Delay(2u);
    st = AUDIO_ReadReg(SCI_CLOCKF, &value);
    if (st != HAL_OK) { goto fail; }
    if (value != AUDIO_CLOCKF) { st = HAL_ERROR; goto fail; }
    st = AUDIO_SPI_Init(SPI_BAUDRATEPRESCALER_16);
    if (st != HAL_OK) { goto fail; }
    st = AUDIO_SetVolume(80u, 80u);
    if (st == HAL_OK) { return HAL_OK; }
fail:
    AUDIO_Reset();
    return st;
}

uint8_t AUDIO_Test(void)
{
    return AUDIO_Init() == HAL_OK;
}

static HAL_StatusTypeDef AUDIO_SDI(const uint8_t *data, uint16_t len)
{
    while (len)
    {
        uint16_t n = len > 32u ? 32u : len;
        HAL_StatusTypeDef st = AUDIO_WaitDREQ();
        if (st != HAL_OK) { return st; }
        HAL_GPIO_WritePin(AUDIO_XCS_PORT, AUDIO_XCS_PIN, GPIO_PIN_SET);
        HAL_GPIO_WritePin(AUDIO_XDCS_PORT, AUDIO_XDCS_PIN, GPIO_PIN_RESET);
        st = HAL_SPI_Transmit(&s_hspi3, data, n, AUDIO_SPI_MS);
        HAL_GPIO_WritePin(AUDIO_XDCS_PORT, AUDIO_XDCS_PIN, GPIO_PIN_SET);
        g_audio_diag[3] = s_hspi3.ErrorCode;
        if (st != HAL_OK) { return st; }
        data += n;
        len -= n;
    }
    return HAL_OK;
}

HAL_StatusTypeDef AUDIO_SendData(const uint8_t *data, uint16_t len)
{
    if (!data || !len || s_state == AUDIO_OFF) { return HAL_ERROR; }
    if (s_state != AUDIO_IDLE && s_state != AUDIO_PLAY) { return HAL_BUSY; }
    s_state = AUDIO_PLAY;
    HAL_StatusTypeDef st = AUDIO_SDI(data, len);
    if (st != HAL_OK) { AUDIO_Reset(); }
    return st;
}

HAL_StatusTypeDef AUDIO_PlayEnd(uint8_t flac)
{
    if (s_state != AUDIO_PLAY) { return HAL_ERROR; }
    uint16_t value, mode;
    uint8_t fill[32];
    HAL_StatusTypeDef st = AUDIO_WriteReg(SCI_WRAMADDR, 0x1E06u);
    if (st != HAL_OK) { goto fail; }
    st = AUDIO_ReadReg(SCI_WRAM, &value);
    if (st != HAL_OK) { goto fail; }
    memset(fill, (uint8_t)value, sizeof(fill));
    for (unsigned left = flac ? 12288u : 2052u; left; )
    {
        unsigned n = left > sizeof(fill) ? sizeof(fill) : left;
        st = AUDIO_SDI(fill, n);
        if (st != HAL_OK) { goto fail; }
        left -= n;
    }
    st = AUDIO_ReadReg(SCI_MODE, &mode);
    if (st != HAL_OK) { goto fail; }
    st = AUDIO_WriteReg(SCI_MODE, mode | SM_CANCEL);
    if (st != HAL_OK) { goto fail; }
    for (unsigned i = 0; i < 64u; ++i)
    {
        st = AUDIO_SDI(fill, sizeof(fill));
        if (st != HAL_OK) { goto fail; }
        st = AUDIO_ReadReg(SCI_MODE, &mode);
        if (st != HAL_OK) { goto fail; }
        if (!(mode & SM_CANCEL)) { s_state = AUDIO_IDLE; return HAL_OK; }
    }
    st = HAL_TIMEOUT;
fail:
    AUDIO_Reset();
    return st;
}

HAL_StatusTypeDef AUDIO_SineTest(uint16_t ms)
{
    /* VS1063a 手册 11.11.1，16 kHz × 8 / 128 = 1 kHz。 */
    static const uint8_t start[16] = {0x53u, 0xEFu, 0x6Eu, 0xA8u};
    static const uint8_t stop[16]  = {0x45u, 0x78u, 0x69u, 0x74u};
    if (ms == 0u || ms > 1000u) { return HAL_ERROR; }
    if (s_state != AUDIO_IDLE) { return HAL_BUSY; }
    /* 手册 11.11：测试必须从硬件复位后的状态开始，播放结束后的 IDLE 也要重新复位。 */
    HAL_StatusTypeDef st = AUDIO_Init();
    if (st != HAL_OK) { return st; }
    st = AUDIO_SetVolume(80u, 80u);
    if (st == HAL_OK) { st = AUDIO_WriteReg(SCI_MODE, SM_SDINEW | SM_TESTS); }
    if (st == HAL_OK) { st = AUDIO_SDI(start, sizeof(start)); }
    if (st == HAL_OK)
    {
        HAL_Delay(ms);
        st = AUDIO_SDI(stop, sizeof(stop));
    }
    if (st != HAL_OK) { AUDIO_Reset(); return st; }
    HAL_Delay(2u);
    return AUDIO_Init();
}

uint8_t AUDIO_IsRecording(void)
{
    return s_state == AUDIO_REC || s_state == AUDIO_DRAIN;
}

HAL_StatusTypeDef AUDIO_RecordStart(void)
{
    /* 手册 11.6，使用 ROM 编码器。每次录音先硬复位，避免第二次录音通道错位。
     * AICTRL3 bit10=1 禁用 WAV 头，格式 1=PCM，通道 2=左路差分麦克风。
     * 仅供基础采集，正式使用前实测采样率与声道，未加载 VLSI 插件。 */
    static const uint16_t ctrl[] = {16000u, 0u, 4096u, 0x0412u};
    if (s_state == AUDIO_PLAY || AUDIO_IsRecording()) { return HAL_BUSY; }
    HAL_StatusTypeDef st = AUDIO_Init();
    if (st != HAL_OK) { return st; }
    s_rec_final = 0u;
    s_rec_last_valid = 0u;
    st = AUDIO_SetVolume(254u, 254u); /* 降低本地监听，避免反馈 */
    if (st != HAL_OK) { goto fail; }
    for (unsigned i = 0; i < 4u; ++i)
    {
        st = AUDIO_WriteReg(SCI_AICTRL0 + i, ctrl[i]);
        if (st != HAL_OK) { goto fail; }
    }
    st = AUDIO_WriteReg(SCI_WRAMADDR, 0u);
    if (st != HAL_OK) { goto fail; }
    st = AUDIO_WriteReg(SCI_MODE, SM_SDINEW | SM_ENCODE | SM_RESET);
    if (st != HAL_OK) { goto fail; }
    HAL_Delay(10u);
    uint16_t mode;
    st = AUDIO_ReadReg(SCI_MODE, &mode);
    if (st != HAL_OK) { goto fail; }
    if (!(mode & SM_ENCODE)) { st = HAL_ERROR; goto fail; }
    s_state = AUDIO_REC;
    return HAL_OK;
fail:
    AUDIO_Reset();
    return st;
}

HAL_StatusTypeDef AUDIO_RecordStop(void)
{
    if (s_state == AUDIO_DRAIN) { return HAL_OK; }
    if (s_state != AUDIO_REC) { return HAL_ERROR; }
    uint16_t mode;
    HAL_StatusTypeDef st = AUDIO_ReadReg(SCI_MODE, &mode);
    if (st == HAL_OK) { st = AUDIO_WriteReg(SCI_MODE, mode | SM_CANCEL); }
    if (st != HAL_OK) { AUDIO_Reset(); return st; }
    s_stop_tick = HAL_GetTick();
    s_state = AUDIO_DRAIN;
    return HAL_OK;
}

HAL_StatusTypeDef AUDIO_RecordRead(uint8_t *buf, uint16_t capacity, uint16_t *actual)
{
    if (!actual) { return HAL_ERROR; }
    *actual = 0u;
    if (!buf || capacity < 2u || !AUDIO_IsRecording()) { return HAL_ERROR; }
    uint16_t words, value;
    HAL_StatusTypeDef st = AUDIO_ReadReg(SCI_HDAT1, &words);
    if (st != HAL_OK) { goto fail; }
    g_audio_diag[5] = words;
    if (words > 3712u) { st = HAL_ERROR; goto fail; }
    if (words > capacity / 2u) { words = capacity / 2u; }
    for (uint16_t i = 0; i < words; ++i)
    {
        st = AUDIO_ReadReg(SCI_HDAT0, &value);
        if (st != HAL_OK) { goto fail; }
        /* SCI 高字节先到，按芯片输出顺序保存，以免小端 MCU 交换相邻字节。 */
        buf[(*actual)++] = (uint8_t)(value >> 8);
        buf[(*actual)++] = (uint8_t)value;
    }
    if (s_state == AUDIO_DRAIN)
    {
        if (!s_rec_final && words == 0u)
        {
            st = AUDIO_ReadReg(SCI_MODE, &value);
            if (st != HAL_OK) { goto fail; }
            if (!(value & SM_CANCEL))
            {
                /* 手册 11.6.2 收尾：读 endFillByte；bit15 为 1 时 bit7:0 是
                 * 奇数长度文件的最后一个字节；随后向 endFillByte 写 0。 */
                st = AUDIO_WriteReg(SCI_WRAMADDR, AUDIO_ENDFILL_ADDR);
                if (st != HAL_OK) { goto fail; }
                st = AUDIO_ReadReg(SCI_WRAM, &value);
                if (st != HAL_OK) { goto fail; }
                st = AUDIO_WriteReg(SCI_WRAMADDR, AUDIO_ENDFILL_ADDR);
                if (st != HAL_OK) { goto fail; }
                st = AUDIO_WriteReg(SCI_WRAM, 0u);
                if (st != HAL_OK) { goto fail; }
                s_rec_final = 1u;
                if (value & 0x8000u)
                {
                    s_rec_last = (uint8_t)value;
                    s_rec_last_valid = 1u;
                }
            }
        }
        if (s_rec_final && s_rec_last_valid && *actual == 0u)
        {
            buf[0] = s_rec_last;
            *actual = 1u;
            s_rec_last_valid = 0u;
            return HAL_OK;
        }
        if (s_rec_final && !s_rec_last_valid && *actual == 0u)
        {
            st = AUDIO_ReadReg(SCI_MODE, &value);
            if (st != HAL_OK) { goto fail; }
            if (!(value & (SM_CANCEL | SM_ENCODE)))
            {
                AUDIO_Reset();
                return HAL_OK;
            }
        }
        if ((uint32_t)(HAL_GetTick() - s_stop_tick) > 2000u)
        {
            st = HAL_TIMEOUT;
            goto fail;
        }
    }
    return HAL_OK;
fail:
    AUDIO_Reset();
    return st;
}
