/**
 * @file    bsp_flash.c
 * @brief   W25Q256JVEIQ (U301) 驱动 —— QUADSPI_BK1 单线模式，自包含 GPIO/寄存器初始化
 *
 * 说明：直接操作 QUADSPI 寄存器（间接读写，单线 Mode 0 @10MHz）。
 * 启动触发（RM0394）：无地址 -> 写 CCR；带地址无数据 -> 写 AR（在 CCR 后）；
 *           带数据写 -> 首笔 DR。寄存器顺序颠倒会导致传输不启动。
 */
#include "includes.h"

/* 指令集（W25Q256JV Rev G） */
#define FLASH_CMD_WREN          0x06u
#define FLASH_CMD_RDSR1         0x05u
#define FLASH_CMD_READ          0x03u
#define FLASH_CMD_PP            0x02u
#define FLASH_CMD_SE            0x20u
#define FLASH_CMD_RDID          0x9Fu

/* CCR 字段：单线、24 位地址、间接读/写 */
#define FLASH_CCR_IMODE_1L      (0x1u << QUADSPI_CCR_IMODE_Pos)
#define FLASH_CCR_ADMODE_1L     (0x1u << QUADSPI_CCR_ADMODE_Pos)
#define FLASH_CCR_ADSIZE_24B    (0x2u << QUADSPI_CCR_ADSIZE_Pos)
#define FLASH_CCR_DMODE_1L      (0x1u << QUADSPI_CCR_DMODE_Pos)
#define FLASH_CCR_FMODE_IW      (0x0u << QUADSPI_CCR_FMODE_Pos)
#define FLASH_CCR_FMODE_IR      (0x1u << QUADSPI_CCR_FMODE_Pos)

#define FLASH_CMD_TIMEOUT_MS    100u
#define FLASH_PP_TIMEOUT_MS     10u     /* tPP 最大 3ms，留裕量 */
#define FLASH_SE_TIMEOUT_MS     500u    /* tSE 最大 400ms，留裕量 */
#define FLASH_FIFO_CHUNK        32u     /* 读分块大小（流式收数，不受 FIFO 深度限制） */

/* 测试参数：sector0/sector1 为破坏性测试区（会擦除），仅空片/测试区可跑
 * 注意：NOR Flash 编程只能把 1 写成 0，同一页不能在不擦除的情况下写第二遍，
 *       故跨页测试区选在 0x1F0（页1尾+页2头），与主图案页0、sector1 互不重叠 */
#define FLASH_TEST_ADDR_A       0x000000u
#define FLASH_TEST_ADDR_B       0x001000u
#define FLASH_TEST_CROSS_OFF    0x0001F0u   /* 32B 写跨越 0x200 的 256B 页边界 */

static uint8_t s_inited;
static uint8_t s_wr[256];
static uint8_t s_rd[256];
static uint8_t s_wr2[32];
static uint8_t s_rd2[32];
static uint8_t s_wr3[16];
static uint8_t s_rd3[16];

static void FLASH_ClearFlags(void)
{
    QUADSPI->FCR = QUADSPI_FCR_CTCF_Msk | QUADSPI_FCR_CTEF_Msk |
                   QUADSPI_FCR_CTOF_Msk | QUADSPI_FCR_CSMF_Msk;
}

/* 超时/出错时中止当前传输并清标志，避免 BUSY 挂死后续命令 */
static void FLASH_Abort(void)
{
    uint32_t guard = 100000u;

    QUADSPI->CR |= QUADSPI_CR_ABORT_Msk;
    while (((QUADSPI->SR & QUADSPI_SR_BUSY_Msk) != 0u) && (guard-- > 0u)) {
    }
    FLASH_ClearFlags();
}

/* 事务开始前等外设 BUSY 清零：TCF 先置位、BUSY 后清零，
 * 紧接着写 CCR 可能落在 BUSY=1 窗口被忽略，导致传输永不启动 */
static HAL_StatusTypeDef FLASH_WaitIdle(void)
{
    uint32_t t0 = HAL_GetTick();

    while ((QUADSPI->SR & QUADSPI_SR_BUSY_Msk) != 0u) {
        if ((HAL_GetTick() - t0) > FLASH_CMD_TIMEOUT_MS) {
            return HAL_TIMEOUT;
        }
    }
    return HAL_OK;
}

/* 写 CCR 并确认外设已启动（BUSY 或 TCF 置位）；若被忽略则补写一次 */
static void FLASH_Start(uint32_t ccr)
{
    uint32_t guard = 1000u;

    QUADSPI->CCR = ccr;
    while (((QUADSPI->SR & (QUADSPI_SR_BUSY_Msk | QUADSPI_SR_TCF_Msk)) == 0u) &&
           (guard-- > 0u)) {
    }
    if ((QUADSPI->SR & (QUADSPI_SR_BUSY_Msk | QUADSPI_SR_TCF_Msk)) == 0u) {
        QUADSPI->CCR = ccr;
    }
}

static HAL_StatusTypeDef FLASH_WaitTCF(uint32_t timeout_ms)
{
    uint32_t t0 = HAL_GetTick();

    while ((QUADSPI->SR & QUADSPI_SR_TCF_Msk) == 0u) {
        if ((QUADSPI->SR & QUADSPI_SR_TEF_Msk) != 0u) {
            return HAL_ERROR;
        }
        if ((HAL_GetTick() - t0) > timeout_ms) {
            return HAL_TIMEOUT;
        }
    }
    return HAL_OK;
}

/* 仅指令帧（WREN 等）：无地址、无数据 */
static HAL_StatusTypeDef FLASH_CmdOnly(uint8_t instr)
{
    HAL_StatusTypeDef st;

    FLASH_ClearFlags();
    if (FLASH_WaitIdle() != HAL_OK) {
        return HAL_TIMEOUT;
    }
    FLASH_Start((uint32_t)instr | FLASH_CCR_IMODE_1L | FLASH_CCR_FMODE_IW);
    st = FLASH_WaitTCF(FLASH_CMD_TIMEOUT_MS);
    if (st != HAL_OK) {
        FLASH_Abort();
    }
    FLASH_ClearFlags();
    return st;
}

/* 指令+24 位地址、无数据帧（SE 等） */
static HAL_StatusTypeDef FLASH_CmdAddr(uint8_t instr, uint32_t addr)
{
    HAL_StatusTypeDef st;

    FLASH_ClearFlags();
    if (FLASH_WaitIdle() != HAL_OK) {
        return HAL_TIMEOUT;
    }
    /* RM0394：ADMODE!=0 且无数据相位时，启动触发是 AR 写入（须在 CCR 之后）。
     * 先 AR 后 CCR 会让传输永不启动（CCR 锁存但 BUSY/TCF 均 0） */
    QUADSPI->CCR = (uint32_t)instr | FLASH_CCR_IMODE_1L |
                   FLASH_CCR_ADMODE_1L | FLASH_CCR_ADSIZE_24B |
                   FLASH_CCR_FMODE_IW;
    QUADSPI->AR = addr;
    st = FLASH_WaitTCF(FLASH_CMD_TIMEOUT_MS);
    if (st != HAL_OK) {
        FLASH_Abort();
    }
    FLASH_ClearFlags();
    return st;
}

/* 间接读：流式收数。L4 QUADSPI FIFO 仅 16B（RM0392），FIFO 满时外设暂停时钟、
 * TCF 要等收齐 DLR+1 字节才置位 —— "先等 TCF 再取数" 在 len>FIFO 时死锁。
 * 这里边收边取，FIFO 不积压，任意 len 均可完成 */
static HAL_StatusTypeDef FLASH_ReadFifo(uint8_t instr, uint8_t has_addr,
                                        uint32_t addr, uint8_t *buf,
                                        uint32_t len)
{
    uint32_t ccr, got, t0, sr;

    FLASH_ClearFlags();
    if (FLASH_WaitIdle() != HAL_OK) {
        return HAL_TIMEOUT;
    }
    QUADSPI->DLR = len - 1u;
    ccr = (uint32_t)instr | FLASH_CCR_IMODE_1L | FLASH_CCR_DMODE_1L |
          FLASH_CCR_FMODE_IR;
    if (has_addr != 0u) {
        ccr |= FLASH_CCR_ADMODE_1L | FLASH_CCR_ADSIZE_24B;
        QUADSPI->CCR = ccr;
        QUADSPI->AR = addr;      /* 带地址：AR 写入才是启动触发 */
    } else {
        FLASH_Start(ccr);        /* 无地址：CCR 写入即触发 */
    }

    got = 0u;
    t0 = HAL_GetTick();
    for (;;) {
        sr = QUADSPI->SR;
        if ((sr & QUADSPI_SR_TEF_Msk) != 0u) {
            FLASH_Abort();
            FLASH_ClearFlags();
            return HAL_ERROR;
        }
        /* 随到随取，避免 FIFO 满暂停 */
        while (((QUADSPI->SR & QUADSPI_SR_FLEVEL_Msk) != 0u) && (got < len)) {
            buf[got++] = *(__IO uint8_t *)&QUADSPI->DR;
        }
        if (((sr & QUADSPI_SR_TCF_Msk) != 0u) || (got >= len)) {
            break;
        }
        if ((HAL_GetTick() - t0) > FLASH_CMD_TIMEOUT_MS) {
            FLASH_Abort();
            FLASH_ClearFlags();
            return HAL_TIMEOUT;
        }
    }
    /* TCF 后 FIFO 里可能还有剩余字节 */
    while ((got < len) && ((QUADSPI->SR & QUADSPI_SR_FLEVEL_Msk) != 0u)) {
        buf[got++] = *(__IO uint8_t *)&QUADSPI->DR;
    }
    FLASH_ClearFlags();
    return HAL_OK;
}

/* 间接写：len 1~256，逐字节等 FTF（FIFO 有空位）再填 DR */
static HAL_StatusTypeDef FLASH_WriteFifo(uint8_t instr, uint32_t addr,
                                         const uint8_t *buf, uint32_t len)
{
    HAL_StatusTypeDef st;
    uint32_t i, t0;

    FLASH_ClearFlags();
    if (FLASH_WaitIdle() != HAL_OK) {
        return HAL_TIMEOUT;
    }
    QUADSPI->DLR = len - 1u;
    /* FMODE=00 且 DMODE!=0：首笔 DR 写入触发；CCR/AR 须先就绪 */
    QUADSPI->CCR = (uint32_t)instr | FLASH_CCR_IMODE_1L |
                   FLASH_CCR_ADMODE_1L | FLASH_CCR_ADSIZE_24B |
                   FLASH_CCR_DMODE_1L | FLASH_CCR_FMODE_IW;
    QUADSPI->AR = addr;

    for (i = 0u; i < len; i++) {
        t0 = HAL_GetTick();
        while ((QUADSPI->SR & QUADSPI_SR_FTF_Msk) == 0u) {
            if ((QUADSPI->SR & QUADSPI_SR_TEF_Msk) != 0u) {
                FLASH_Abort();
                return HAL_ERROR;
            }
            if ((HAL_GetTick() - t0) > FLASH_CMD_TIMEOUT_MS) {
                FLASH_Abort();
                return HAL_TIMEOUT;
            }
        }
        *(__IO uint8_t *)&QUADSPI->DR = buf[i];
    }

    st = FLASH_WaitTCF(FLASH_CMD_TIMEOUT_MS);
    if (st != HAL_OK) {
        FLASH_Abort();
    }
    FLASH_ClearFlags();
    return st;
}

HAL_StatusTypeDef FLASH_Init(void)
{
    GPIO_InitTypeDef g = {0};

    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_QSPI_CLK_ENABLE();

    /* 先驱高 /WP、/HOLD//RESET 解除保护/hold，再切总线引脚到 AF10 */
    HAL_GPIO_WritePin(FLASH_IO2_GPIO_PORT, FLASH_IO2_PIN | FLASH_IO3_PIN,
                      GPIO_PIN_SET);
    g.Pin   = FLASH_IO2_PIN | FLASH_IO3_PIN;
    g.Mode  = GPIO_MODE_OUTPUT_PP;
    g.Pull  = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(FLASH_IO2_GPIO_PORT, &g);

    g.Pin       = FLASH_CLK_PIN | FLASH_NCS_PIN | FLASH_IO0_PIN | FLASH_IO1_PIN;
    g.Mode      = GPIO_MODE_AF_PP;
    g.Pull      = GPIO_NOPULL;
    g.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = FLASH_QSPI_AF;
    HAL_GPIO_Init(FLASH_CLK_GPIO_PORT, &g);

    /* EN=0 时配置 DCR：Mode 0、CS 保持 2 周期(>=50ns)、32MB->FSIZE=24 */
    QUADSPI->CR  = 0u;
    QUADSPI->DCR = (0u << QUADSPI_DCR_CKMODE_Pos) |
                   (2u << QUADSPI_DCR_CSHT_Pos) |
                   (24u << QUADSPI_DCR_FSIZE_Pos);
    /* 80MHz/(7+1)=10MHz；NCS 由外设硬件管理（R304 上拉保证空闲 deselect） */
    QUADSPI->CR = (7u << QUADSPI_CR_PRESCALER_Pos) | QUADSPI_CR_EN_Msk;
    FLASH_ClearFlags();

    HAL_Delay(5);   /* tPUW：上电 5ms 内编程/擦除/写指令被忽略 */
    s_inited = 1u;
    return HAL_OK;
}

HAL_StatusTypeDef FLASH_ReadID(uint8_t id[3])
{
    if ((id == NULL) || (s_inited == 0u)) {
        return HAL_ERROR;
    }
    return FLASH_ReadFifo(FLASH_CMD_RDID, 0u, 0u, id, 3u);
}

HAL_StatusTypeDef FLASH_ReadStatus(uint8_t *sr1)
{
    if ((sr1 == NULL) || (s_inited == 0u)) {
        return HAL_ERROR;
    }
    return FLASH_ReadFifo(FLASH_CMD_RDSR1, 0u, 0u, sr1, 1u);
}

HAL_StatusTypeDef FLASH_WriteEnable(void)
{
    if (s_inited == 0u) {
        return HAL_ERROR;
    }
    return FLASH_CmdOnly(FLASH_CMD_WREN);
}

HAL_StatusTypeDef FLASH_WaitBusy(uint32_t timeout_ms)
{
    HAL_StatusTypeDef st;
    uint8_t sr = 0;
    uint32_t t0;

    if (s_inited == 0u) {
        return HAL_ERROR;
    }
    t0 = HAL_GetTick();
    for (;;) {
        st = FLASH_ReadStatus(&sr);
        if (st != HAL_OK) {
            return st;
        }
        if ((sr & 0x01u) == 0u) {
            return HAL_OK;
        }
        if ((HAL_GetTick() - t0) > timeout_ms) {
            return HAL_TIMEOUT;
        }
    }
}

HAL_StatusTypeDef FLASH_Read(uint32_t addr, uint8_t *buf, uint32_t len)
{
    HAL_StatusTypeDef st;
    uint32_t n;

    if ((buf == NULL) || (len == 0u) || (s_inited == 0u) ||
        ((addr + len) > W25Q_SIZE_BYTES)) {
        return HAL_ERROR;
    }
    /* 分块发 03h + 流式收数，地址自增 */
    while (len > 0u) {
        n = (len > FLASH_FIFO_CHUNK) ? FLASH_FIFO_CHUNK : len;
        st = FLASH_ReadFifo(FLASH_CMD_READ, 1u, addr, buf, n);
        if (st != HAL_OK) {
            return st;
        }
        addr += n;
        buf  += n;
        len  -= n;
    }
    return HAL_OK;
}

HAL_StatusTypeDef FLASH_PageProgram(uint32_t addr, const uint8_t *buf,
                                    uint32_t len)
{
    HAL_StatusTypeDef st;

    if ((buf == NULL) || (len == 0u) || (len > W25Q_PAGE_SIZE) ||
        (s_inited == 0u) || ((addr + len) > W25Q_SIZE_BYTES) ||
        (((addr % W25Q_PAGE_SIZE) + len) > W25Q_PAGE_SIZE)) {
        return HAL_ERROR;
    }
    st = FLASH_WriteEnable();
    if (st != HAL_OK) {
        return st;
    }
    st = FLASH_WriteFifo(FLASH_CMD_PP, addr, buf, len);
    if (st != HAL_OK) {
        return st;
    }
    return FLASH_WaitBusy(FLASH_PP_TIMEOUT_MS);
}

HAL_StatusTypeDef FLASH_BufferWrite(uint32_t addr, const uint8_t *buf,
                                    uint32_t len)
{
    HAL_StatusTypeDef st;
    uint32_t n, remain;

    if ((buf == NULL) || (len == 0u) || (s_inited == 0u) ||
        ((addr + len) > W25Q_SIZE_BYTES)) {
        return HAL_ERROR;
    }
    /* 未页对齐先补齐当前页，再整页写，最后写余数（同 bsp_ee 分页风格） */
    if ((addr % W25Q_PAGE_SIZE) != 0u) {
        remain = W25Q_PAGE_SIZE - (addr % W25Q_PAGE_SIZE);
        n = (len < remain) ? len : remain;
        st = FLASH_PageProgram(addr, buf, n);
        if (st != HAL_OK) {
            return st;
        }
        addr += n;
        buf  += n;
        len  -= n;
    }
    while (len >= W25Q_PAGE_SIZE) {
        st = FLASH_PageProgram(addr, buf, W25Q_PAGE_SIZE);
        if (st != HAL_OK) {
            return st;
        }
        addr += W25Q_PAGE_SIZE;
        buf  += W25Q_PAGE_SIZE;
        len  -= W25Q_PAGE_SIZE;
    }
    if (len > 0u) {
        st = FLASH_PageProgram(addr, buf, len);
    }
    else {
        st = HAL_OK;
    }
    return st;
}

HAL_StatusTypeDef FLASH_SectorErase(uint32_t addr)
{
    HAL_StatusTypeDef st;

    if ((s_inited == 0u) || ((addr % W25Q_SECTOR_SIZE) != 0u) ||
        (addr >= W25Q_SIZE_BYTES)) {
        return HAL_ERROR;
    }
    st = FLASH_WriteEnable();
    if (st != HAL_OK) {
        return st;
    }
    st = FLASH_CmdAddr(FLASH_CMD_SE, addr);
    if (st != HAL_OK) {
        return st;
    }
    return FLASH_WaitBusy(FLASH_SE_TIMEOUT_MS);
}

/**
  * @brief  W25Q256JV 读写测试（破坏性：擦除 sector0/1，仅空片/测试区可跑）
  * @retval 1=PASS，0=FAIL
  */
uint8_t FLASH_Test(void)
{
    HAL_StatusTypeDef st;
    uint8_t id[3];
    uint32_t i;

    printf("\r\n[FLASH_TEST] start... (drv v8)\r\n");

    if (FLASH_Init() != HAL_OK) {
        printf("[FLASH_TEST] FAIL: init\r\n");
        return 0;
    }
    st = FLASH_ReadID(id);
    printf("[FLASH_TEST] ID=%02X %02X %02X (expect EF 40 19)\r\n",
           id[0], id[1], id[2]);
    if ((st != HAL_OK) || (id[0] != FLASH_JEDEC_MFR) ||
        (id[1] != FLASH_JEDEC_TYPE) || (id[2] != FLASH_JEDEC_CAP)) {
        printf("[FLASH_TEST] FAIL: id (hal=%lu)\r\n", (unsigned long)st);
        return 0;
    }

    if ((FLASH_SectorErase(FLASH_TEST_ADDR_A) != HAL_OK) ||
        (FLASH_SectorErase(FLASH_TEST_ADDR_B) != HAL_OK)) {
        printf("[FLASH_TEST] FAIL: erase\r\n");
        return 0;
    }
    st = FLASH_Read(FLASH_TEST_ADDR_A, s_rd, 8u);
    if (st != HAL_OK) {
        printf("[FLASH_TEST] FAIL: read erased (hal=%lu)\r\n",
               (unsigned long)st);
        return 0;
    }
    for (i = 0u; i < 8u; i++) {
        if (s_rd[i] != 0xFFu) {
            printf("[FLASH_TEST] FAIL: not erased @%lu =0x%02X\r\n",
                   (unsigned long)i, s_rd[i]);
            return 0;
        }
    }

    /* 三组写入区互不重叠：页 0 整页 256B、0x1F0 跨 0x200 页界 32B、sector1 16B */
    for (i = 0u; i < 256u; i++) {
        s_wr[i] = (uint8_t)i;
    }
    for (i = 0u; i < 32u; i++) {
        s_wr2[i] = (uint8_t)(0xA5u ^ i);
    }
    for (i = 0u; i < 16u; i++) {
        s_wr3[i] = (uint8_t)(0x5Au + i);
    }

    if ((FLASH_BufferWrite(FLASH_TEST_ADDR_A, s_wr, 256u) != HAL_OK) ||
        (FLASH_BufferWrite(FLASH_TEST_ADDR_A + FLASH_TEST_CROSS_OFF,
                           s_wr2, 32u) != HAL_OK) ||
        (FLASH_BufferWrite(FLASH_TEST_ADDR_B, s_wr3, 16u) != HAL_OK)) {
        printf("[FLASH_TEST] FAIL: write\r\n");
        return 0;
    }

    st = FLASH_Read(FLASH_TEST_ADDR_A, s_rd, 256u);
    if (st == HAL_OK) {
        st = FLASH_Read(FLASH_TEST_ADDR_A + FLASH_TEST_CROSS_OFF, s_rd2, 32u);
    }
    if (st == HAL_OK) {
        st = FLASH_Read(FLASH_TEST_ADDR_B, s_rd3, 16u);
    }
    if (st != HAL_OK) {
        printf("[FLASH_TEST] FAIL: read back (hal=%lu)\r\n",
               (unsigned long)st);
        return 0;
    }
    for (i = 0u; i < 256u; i++) {
        if (s_rd[i] != s_wr[i]) {
            printf("[FLASH_TEST] FAIL: data @0x%06lX wr=0x%02X rd=0x%02X\r\n",
                   (unsigned long)(FLASH_TEST_ADDR_A + i), s_wr[i], s_rd[i]);
            return 0;
        }
    }
    for (i = 0u; i < 32u; i++) {
        if (s_rd2[i] != s_wr2[i]) {
            printf("[FLASH_TEST] FAIL: cross-page @0x%06lX wr=0x%02X "
                   "rd=0x%02X\r\n",
                   (unsigned long)(FLASH_TEST_ADDR_A + FLASH_TEST_CROSS_OFF + i),
                   s_wr2[i], s_rd2[i]);
            return 0;
        }
    }
    for (i = 0u; i < 16u; i++) {
        if (s_rd3[i] != s_wr3[i]) {
            printf("[FLASH_TEST] FAIL: sector1 @0x%06lX wr=0x%02X rd=0x%02X\r\n",
                   (unsigned long)(FLASH_TEST_ADDR_B + i), s_wr3[i], s_rd3[i]);
            return 0;
        }
    }

    printf("[FLASH_TEST] PASS (256B page + 32B cross-page + 16B sector1)\r\n");
    return 1;
}
