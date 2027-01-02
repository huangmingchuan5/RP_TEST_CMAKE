/**
 * @file    bsp_lora.c
 * @brief   泽耀 A39C 无线串口，阻塞发送，USART2 中断接收
 */
#include "bsp_lora.h"
#include <string.h>

#define LORA_RX_SIZE         512u
#define LORA_RX_MASK         (LORA_RX_SIZE - 1u)
#define LORA_AUX_TIMEOUT     1500u

static UART_HandleTypeDef s_huart2;
static uint8_t s_rx[LORA_RX_SIZE];
static volatile uint16_t s_head, s_tail;
static uint8_t s_init;
static LORA_Mode_t s_mode;

volatile uint32_t g_lora_diag[6];
char g_lora_version[64];

static void LORA_GPIO_Init(void)
{
    GPIO_InitTypeDef g = {0};

    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_USART2_CLK_ENABLE();

    /* 先保持复位，再设正常工作状态。PD2 为 SDMMC_CMD，不能整口覆盖。 */
    HAL_GPIO_WritePin(GPIOD, LORA_NRST_PIN, GPIO_PIN_RESET);
    g.Pin   = LORA_NRST_PIN;
    g.Mode  = GPIO_MODE_OUTPUT_OD;
    g.Pull  = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOD, &g);

    GPIOD->BSRR = LORA_MD0_PIN | ((uint32_t)LORA_MD1_PIN << 16);
    g.Pin  = LORA_MD0_PIN | LORA_MD1_PIN;
    g.Mode = GPIO_MODE_OUTPUT_PP;
    HAL_GPIO_Init(GPIOD, &g);

    g.Pin  = LORA_AUX_PIN;
    g.Mode = GPIO_MODE_INPUT;
    g.Pull = GPIO_PULLDOWN;
    HAL_GPIO_Init(GPIOD, &g);

    g.Pin       = LORA_TX_PIN | LORA_RX_PIN;
    g.Mode      = GPIO_MODE_AF_PP;
    g.Pull      = GPIO_PULLUP;
    g.Speed     = GPIO_SPEED_FREQ_HIGH;
    g.Alternate = LORA_UART_AF;
    HAL_GPIO_Init(GPIOD, &g);
}

static HAL_StatusTypeDef LORA_UART_Init(uint32_t baud)
{
    s_huart2.Instance          = USART2;
    s_huart2.Init.BaudRate     = baud;
    s_huart2.Init.WordLength   = UART_WORDLENGTH_8B;
    s_huart2.Init.StopBits     = UART_STOPBITS_1;
    s_huart2.Init.Parity       = UART_PARITY_NONE;
    s_huart2.Init.Mode         = UART_MODE_TX_RX;
    s_huart2.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    s_huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    return HAL_UART_Init(&s_huart2);
}

static HAL_StatusTypeDef LORA_WaitAUX(void)
{
    uint32_t start = HAL_GetTick();
    do
    {
        if (HAL_GPIO_ReadPin(GPIOD, LORA_AUX_PIN) == GPIO_PIN_SET)
        {
            HAL_Delay(2u);
            if (HAL_GPIO_ReadPin(GPIOD, LORA_AUX_PIN) == GPIO_PIN_SET) { return HAL_OK; }
        }
        HAL_Delay(1u);
    } while ((uint32_t)(HAL_GetTick() - start) < LORA_AUX_TIMEOUT);

    g_lora_diag[5]++;
    return HAL_TIMEOUT;
}

uint8_t LORA_IsReady(void)
{
    return s_init && s_mode != LORA_MODE_SLEEP &&
           HAL_GPIO_ReadPin(GPIOD, LORA_AUX_PIN) == GPIO_PIN_SET;
}

static void LORA_StartRx(void)
{
    s_head = s_tail = 0u;
    USART2->RQR = USART_RQR_RXFRQ;
    USART2->ICR = USART_ICR_ORECF | USART_ICR_NECF | USART_ICR_FECF | USART_ICR_PECF;
    HAL_NVIC_ClearPendingIRQ(USART2_IRQn);
    SET_BIT(USART2->CR1, USART_CR1_RXNEIE);
    HAL_NVIC_EnableIRQ(USART2_IRQn);
}

HAL_StatusTypeDef LORA_Init(void)
{
    HAL_StatusTypeDef st;
    s_init = 0u;
    g_lora_diag[4] = 0xFFu;
    HAL_NVIC_DisableIRQ(USART2_IRQn);
    LORA_GPIO_Init();
    HAL_Delay(20u);
    st = LORA_UART_Init(LORA_BAUDRATE);
    if (st != HAL_OK) { return st; }
    HAL_GPIO_WritePin(GPIOD, LORA_NRST_PIN, GPIO_PIN_SET);

    HAL_Delay(100u);
    st = LORA_WaitAUX();
    if (st != HAL_OK) { return st; }
    HAL_NVIC_SetPriority(USART2_IRQn, 6u, 0u);
    LORA_StartRx();
    s_mode = LORA_MODE_NORMAL;
    g_lora_diag[4] = s_mode;
    s_init = 1u;
    return HAL_OK;
}

HAL_StatusTypeDef LORA_SetMode(LORA_Mode_t mode)
{
    HAL_StatusTypeDef st;
    if (!s_init || (unsigned)mode > LORA_MODE_SLEEP) { return HAL_ERROR; }
    if (mode == s_mode) { return HAL_OK; }
    if (s_mode != LORA_MODE_SLEEP)
    {
        st = LORA_WaitAUX();
        if (st != HAL_OK) { return st; }
        /* 手册 8.2：AUX 变高后至少等待 T1/T3=10 ms 空闲消抖，再改 MD0/MD1。 */
        HAL_Delay(10u);
    }

    HAL_NVIC_DisableIRQ(USART2_IRQn);
    CLEAR_BIT(USART2->CR1, USART_CR1_RXNEIE);
    s_init = 0u;
    g_lora_diag[4] = 0xFFu;

    /* 一次写入两个模式位，避免中间状态。 */
    uint32_t high = (mode == LORA_MODE_CONFIG) ? 0u : LORA_MD0_PIN;
    if (mode == LORA_MODE_SLEEP) { high |= LORA_MD1_PIN; }
    uint32_t low = (LORA_MD0_PIN | LORA_MD1_PIN) & ~high;
    GPIOD->BSRR = high | (low << 16);
    HAL_Delay(100u);
    s_head = s_tail = 0u;
    if (mode != LORA_MODE_SLEEP)
    {
        st = LORA_UART_Init(mode == LORA_MODE_CONFIG ? 9600u : LORA_BAUDRATE);
        if (st != HAL_OK) { return st; }
        st = LORA_WaitAUX();
        if (st != HAL_OK) { return st; }
        LORA_StartRx();
    }
    s_mode = mode;
    g_lora_diag[4] = mode;
    s_init = 1u;
    return HAL_OK;
}

void USART2_IRQHandler(void)
{
    uint32_t flags = USART2->ISR;
    uint32_t err = flags & (USART_ISR_ORE | USART_ISR_NE | USART_ISR_FE | USART_ISR_PE);
    if (err)
    {
        USART2->ICR = err;  /* L431 的 PE/FE/NE/ORE 清除位与 ISR 位号对应 */
        g_lora_diag[2]++;
        g_lora_diag[3] = err;
    }
    if (flags & USART_ISR_RXNE)
    {
        uint8_t data = (uint8_t)USART2->RDR;
        if (err & (USART_ISR_NE | USART_ISR_FE | USART_ISR_PE)) { return; }
        uint16_t next = (s_head + 1u) & LORA_RX_MASK;
        if (next == s_tail) { g_lora_diag[1]++; return; }
        s_rx[s_head] = data;
        __DMB();
        s_head = next;
        g_lora_diag[0]++;
    }
}

uint16_t LORA_Available(void)
{
    return (s_head - s_tail) & LORA_RX_MASK;
}

uint16_t LORA_ReadData(uint8_t *buf, uint16_t size)
{
    if (!buf || !s_init) { return 0u; }
    uint16_t n = LORA_Available();
    if (n > size) { n = size; }
    __DMB();
    uint16_t tail = s_tail;
    for (uint16_t i = 0u; i < n; i++)
    {
        buf[i] = s_rx[tail];
        tail = (tail + 1u) & LORA_RX_MASK;
    }
    __DMB();
    s_tail = tail;
    return n;
}

void LORA_FlushRx(void)
{
    s_tail = s_head;
}

HAL_StatusTypeDef LORA_SendData(const uint8_t *data, uint16_t len)
{
    if (!data || !len || !s_init || s_mode == LORA_MODE_SLEEP) { return HAL_ERROR; }
    HAL_StatusTypeDef st = LORA_WaitAUX();
    if (st != HAL_OK) { return st; }
    uint32_t ms = 100u + (uint32_t)len * 10000u / s_huart2.Init.BaudRate;
    st = HAL_UART_Transmit(&s_huart2, data, len, ms);
    SET_BIT(USART2->CR1, USART_CR1_RXNEIE);
    return st;
}

uint8_t LORA_Test(void)
{
    static const uint8_t cmd[] = {0x00, 0x00, 0x01};  /* A39C 读取版本号 */
    uint16_t n = 0u;
    g_lora_version[0] = '\0';
    if (LORA_Init() != HAL_OK) { return 0u; }
    if (LORA_SetMode(LORA_MODE_CONFIG) != HAL_OK)
    {
        (void)LORA_Init();
        return 0u;
    }
    if (LORA_SendData(cmd, sizeof(cmd)) == HAL_OK)
    {
        uint32_t start = HAL_GetTick(), last = start;
        while ((uint32_t)(HAL_GetTick() - start) < 500u && n < sizeof(g_lora_version)-1u)
        {
            uint16_t got = LORA_ReadData((uint8_t *)&g_lora_version[n],
                                         sizeof(g_lora_version)-1u-n);
            n += got;
            if (got) { last = HAL_GetTick(); }
            if (n && (uint32_t)(HAL_GetTick()-last) >= 20u) { break; }
            HAL_Delay(1u);
        }
    }
    g_lora_version[n] = '\0';
    if (LORA_SetMode(LORA_MODE_NORMAL) != HAL_OK)
    {
        (void)LORA_Init();
        return 0u;
    }
    /* 手册 6.1 版本应答为 ASCII 文本，示例为 A39-T400A22S1a-xxxx（不含 C）。 */
    return strstr(g_lora_version, "A39") != NULL;
}
