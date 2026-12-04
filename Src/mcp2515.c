#include "mcp2515.h"
#include "spi.h"



#define MCP_CANINTF       0x2CU
#define MCP_TXB0CTRL      0x30U
#define MCP_TXB0SIDH      0x31U
#define MCP_RXB0CTRL      0x60U
#define MCP_RXB1CTRL      0x70U
#define MCP_TXREQ         0x08U
#define MCP_ABTF          0x40U
#define MCP_TX0IF         0x04U
#define MCP_RX_FLAGS      0x03U
#define MCP_RX_MODE_MASK  0x60U
#define MCP_RTS_TXB0_CMD  0x81U



void MCP2515_Reset(void)
{
    cs_enable();
    spi1_transfer(MCP2515_RESET_CMD);
    cs_disable();
}

uint8_t MCP2515_ReadRegister(uint8_t address)
{
    uint8_t data;
    cs_enable();
    spi1_transfer(MCP2515_READ_CMD);
    spi1_transfer(address);
    data = spi1_transfer(0x00U);
    while(SPI1->SR & SR_BSY);   
    cs_disable();
    return data;
}

void MCP2515_WriteRegister(uint8_t address, uint8_t data)
{
    cs_enable();
    spi1_transfer(MCP2515_WRITE_CMD);
    spi1_transfer(address);
    spi1_transfer(data);
    while (SPI1->SR & SR_BSY);
    cs_disable();
}

void MCP2515_BitModify(uint8_t address, uint8_t mask, uint8_t data)
{
    cs_enable();
    spi1_transfer(MCP2515_BIT_MODIFY_CMD);
    spi1_transfer(address);
    spi1_transfer(mask);
    spi1_transfer(data);
    while (SPI1->SR & SR_BSY);
    cs_disable();
}

uint8_t MCP2515_SetMode(uint8_t mode)
{
    uint8_t ctrl;
    uint8_t status;
    uint32_t timeout = TIMEOUT;

    // 1. Validate mode
    if (mode > MCP2515_MODE_CONFIG)
    {
        return 0;
    }

    // 2. Read CANCTRL
    ctrl = MCP2515_ReadRegister(CANCTRL);
    // 3. Update REQOP[2:0]
    ctrl &= ~REQOP_MASK;
    ctrl |= (mode << 5);

    // 4. Write CANCTRL
    MCP2515_WriteRegister(CANCTRL, ctrl);

    // 5. Wait until OPMOD matches requested mode
    while (timeout--)
    {
        status = MCP2515_ReadRegister(CANSTAT);

        if (((status & OPMOD_MASK) >> 5) == mode)
        {
            return 1;
        }
    }

    // Timeout
    return 0;
}

static void mcp2515_load_txb0(const MCP2515_Frame *frame)
{
    uint8_t header[5] = {0};
    if (frame->extended)
    {
        header[0] = (uint8_t)(frame->id >> 21);
        header[1] = (uint8_t)(((frame->id >> 13) & 0xE0U) |
                              0x08U | ((frame->id >> 16) & 0x03U));
        header[2] = (uint8_t)(frame->id >> 8);
        header[3] = (uint8_t)frame->id;
    }
    else
    {
        header[0] = (uint8_t)(frame->id >> 3);
        header[1] = (uint8_t)((frame->id & 0x07U) << 5);
    }
    header[4] = (uint8_t)(frame->dlc | (frame->rtr ? 0x40U : 0U));

    cs_enable();
    spi1_transfer(MCP2515_WRITE_CMD);
    spi1_transfer(MCP_TXB0SIDH);
    for (uint8_t i = 0; i < 5U; ++i)
        spi1_transfer(header[i]);
    if (!frame->rtr)
        for (uint8_t i = 0; i < frame->dlc; ++i)
            spi1_transfer(frame->data[i]);
    while (SPI1->SR & SR_BSY);
    cs_disable();
}

static void mcp2515_read_rx(uint8_t base, MCP2515_Frame *frame)
{
    uint8_t raw[14]; /* CTRL, SIDH, SIDL, EID8, EID0, DLC, D0..D7 */
    cs_enable();
    spi1_transfer(MCP2515_READ_CMD);
    spi1_transfer(base);
    for (uint8_t i = 0; i < sizeof(raw); ++i)
        raw[i] = spi1_transfer(0U);
    while (SPI1->SR & SR_BSY);
    cs_disable();

    frame->extended = (raw[2] & 0x08U) != 0U;
    frame->id = ((uint32_t)raw[1] << 3) | (raw[2] >> 5);
    if (frame->extended)
        frame->id = (frame->id << 18) | ((uint32_t)(raw[2] & 3U) << 16) |
                    ((uint32_t)raw[3] << 8) | raw[4];
    /* RXRTR in RXBnCTRL works for both standard and extended frames. */
    frame->rtr = (raw[0] & 0x08U) != 0U;
    frame->dlc = raw[5] & 0x0FU;
    if (!frame->rtr)
        for (uint8_t i = 0; i < frame->dlc && i < 8U; ++i)
            frame->data[i] = raw[6U + i];
}

MCP2515_TestResult MCP2515_LoopbackTest(const MCP2515_Frame *tx,
                                      MCP2515_Frame *rx,
                                      uint32_t poll_limit)
{
    if (tx == 0 || rx == 0 || tx == rx || poll_limit == 0U ||
        tx->dlc > 8U || tx->extended > 1U || tx->rtr > 1U ||
        tx->id > (tx->extended ? 0x1FFFFFFFU : 0x7FFU))
        return MCP2515_TEST_INVALID_FRAME;

    *rx = (MCP2515_Frame){0};
    if ((MCP2515_ReadRegister(CANSTAT) & OPMOD_MASK) !=
        (MCP2515_MODE_LOOPBACK << 5))
        return MCP2515_TEST_NOT_LOOPBACK;
    if (MCP2515_ReadRegister(MCP_TXB0CTRL) & MCP_TXREQ)
        return MCP2515_TEST_TX_BUSY;

    uint8_t rx0_mode = MCP2515_ReadRegister(MCP_RXB0CTRL) & MCP_RX_MODE_MASK;
    uint8_t rx1_mode = MCP2515_ReadRegister(MCP_RXB1CTRL) & MCP_RX_MODE_MASK;
    MCP2515_BitModify(MCP_RXB0CTRL, MCP_RX_MODE_MASK, MCP_RX_MODE_MASK);
    MCP2515_BitModify(MCP_RXB1CTRL, MCP_RX_MODE_MASK, MCP_RX_MODE_MASK);
    /* This isolated test owns both RX buffers: discard previous messages. */
    MCP2515_BitModify(MCP_CANINTF, MCP_RX_FLAGS, 0U);
    mcp2515_load_txb0(tx);
    MCP2515_BitModify(MCP_CANINTF, MCP_TX0IF, 0U);

    cs_enable();
    spi1_transfer(MCP_RTS_TXB0_CMD);
    while (SPI1->SR & SR_BSY);
    cs_disable();

    MCP2515_TestResult result = MCP2515_TEST_TX_TIMEOUT;
    for (uint32_t i = 0; i < poll_limit; ++i)
    {
        uint8_t ctrl = MCP2515_ReadRegister(MCP_TXB0CTRL);
        uint8_t flags = MCP2515_ReadRegister(MCP_CANINTF);
        if (!(ctrl & MCP_TXREQ))
        {
            if (ctrl & MCP_ABTF)
                result = MCP2515_TEST_TX_FAILED;
            else if (flags & MCP_TX0IF)
                result = MCP2515_TEST_OK;
            else
                result = MCP2515_TEST_TX_FAILED;
            break;
        }
    }

    if (result == MCP2515_TEST_TX_TIMEOUT)
    {
        /* Request abort; never assume a timed-out buffer is already free. */
        MCP2515_BitModify(MCP_TXB0CTRL, MCP_TXREQ, 0U);
        result = MCP2515_TEST_ABORT_TIMEOUT;
        for (uint32_t i = 0; i < poll_limit; ++i)
        {
            if (!(MCP2515_ReadRegister(MCP_TXB0CTRL) & MCP_TXREQ))
            {
                result = MCP2515_TEST_TX_TIMEOUT;
                break;
            }
        }
    }

    if (result == MCP2515_TEST_OK)
    {
        result = MCP2515_TEST_RX_TIMEOUT;
        for (uint32_t i = 0; i < poll_limit; ++i)
        {
            uint8_t flags = MCP2515_ReadRegister(MCP_CANINTF) & MCP_RX_FLAGS;
            if (flags != 0U)
            {
                uint8_t flag = (flags & 1U) ? 1U : 2U;
                mcp2515_read_rx((flag == 1U) ? MCP_RXB0CTRL : MCP_RXB1CTRL, rx);
                MCP2515_BitModify(MCP_CANINTF, flag, 0U);
                result = MCP2515_TEST_FRAME_MISMATCH;
                if (rx->id == tx->id && rx->extended == tx->extended &&
                    rx->rtr == tx->rtr && rx->dlc == tx->dlc)
                {
                    result = MCP2515_TEST_OK;
                    if (!tx->rtr)
                        for (uint8_t j = 0; j < tx->dlc; ++j)
                            if (rx->data[j] != tx->data[j])
                                result = MCP2515_TEST_FRAME_MISMATCH;
                }
                break;
            }
        }
    }

    MCP2515_BitModify(MCP_RXB0CTRL, MCP_RX_MODE_MASK, rx0_mode);
    MCP2515_BitModify(MCP_RXB1CTRL, MCP_RX_MODE_MASK, rx1_mode);
    return result;
}



