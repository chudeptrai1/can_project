/* Host test: gcc tests/test_loopback.c Src/mcp2515.c -Itests/stubs -IInc
 *                -std=c11 -Wall -Wextra -o <temporary executable>
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "mcp2515.h"
#include "spi.h"

TestSPI test_spi;
static uint8_t regs[256], command, address, mask;
static unsigned phase, rts_count;
static enum { SUCCESS, CORRUPT, NO_TX, NO_RX, ABORT_STUCK, FAILED, RX1 } scenario;

void cs_enable(void) { phase = 0; }
void cs_disable(void)
{
    if (command != 0x81U) return;
    ++rts_count;
    regs[0x30] = 0x08U;
    if (scenario == NO_TX || scenario == ABORT_STUCK) return;
    regs[0x30] = (scenario == FAILED) ? 0x40U : 0U;
    if (scenario == FAILED) return;
    regs[0x2C] |= 4U;
    if (scenario == NO_RX) return;
    uint8_t base = (scenario == RX1) ? 0x70U : 0x60U;
    memcpy(&regs[base + 1], &regs[0x31], 13);
    /* RXRTR lives in CTRL for both frame formats. */
    if (regs[0x35] & 0x40U) regs[base] |= 8U;
    else regs[base] &= (uint8_t)~8U;
    if (scenario == CORRUPT) regs[base + 6] ^= 1U;
    regs[0x2C] |= (scenario == RX1) ? 2U : 1U;
}

uint8_t spi1_transfer(uint8_t byte)
{
    if (phase++ == 0) { command = byte; return 0; }
    if (phase == 2) { address = byte; return 0; }
    if (command == 3U) return regs[address++];
    if (command == 2U) { regs[address++] = byte; return 0; }
    if (command == 5U)
    {
        if (phase == 3) mask = byte;
        else
        {
            if (address == 0x30U && scenario == ABORT_STUCK) return 0;
            regs[address] = (uint8_t)((regs[address] & ~mask) | (byte & mask));
        }
    }
    return 0;
}

static void reset_test(void)
{
    memset(regs, 0, sizeof(regs));
    regs[CANSTAT] = 0x40U;
    regs[0x60] = 0x04U; /* Preserve rollover and RX mode on return. */
    regs[0x70] = 0x20U;
    regs[0x2C] = 0xA7U; /* Stale TX/RX flags and unrelated interrupt flags. */
    rts_count = 0;
    scenario = SUCCESS;
}

int main(void)
{
    MCP2515_Frame tx = {.id = 0x123, .dlc = 8,
        .data = {0, 1, 2, 3, 0x80, 0xA5, 0xFF, 7}}, rx;
    reset_test();
    assert(MCP2515_LoopbackTest(&tx, &rx, 3) == MCP2515_TEST_OK);
    assert(memcmp(tx.data, rx.data, 8) == 0 && rx.id == tx.id);
    assert(regs[0x60] == 4 && regs[0x70] == 0x20);
    assert((regs[0x2C] & 0xA3U) == 0xA0U && rts_count == 1);

    reset_test(); tx.extended = 1; tx.id = 0x1ABCDEF0;
    scenario = RX1;
    assert(MCP2515_LoopbackTest(&tx, &rx, 3) == MCP2515_TEST_OK);
    assert(rx.id == tx.id && rx.extended == 1);
    for (unsigned extended = 0; extended <= 1; ++extended)
    {
        reset_test(); tx.extended = extended; tx.id = extended ? 0x1FFFFFFF : 0x7FF;
        tx.rtr = 1;
        assert(MCP2515_LoopbackTest(&tx, &rx, 3) == MCP2515_TEST_OK);
        assert(rx.rtr == 1);
    }
    tx.rtr = 0;
    reset_test(); scenario = CORRUPT;
    assert(MCP2515_LoopbackTest(&tx, &rx, 3) == MCP2515_TEST_FRAME_MISMATCH);
    reset_test(); scenario = NO_RX;
    assert(MCP2515_LoopbackTest(&tx, &rx, 3) == MCP2515_TEST_RX_TIMEOUT);
    reset_test(); scenario = NO_TX;
    assert(MCP2515_LoopbackTest(&tx, &rx, 3) == MCP2515_TEST_TX_TIMEOUT);
    assert(!(regs[0x30] & 8U));
    reset_test(); scenario = ABORT_STUCK;
    assert(MCP2515_LoopbackTest(&tx, &rx, 3) == MCP2515_TEST_ABORT_TIMEOUT);
    reset_test(); scenario = FAILED;
    assert(MCP2515_LoopbackTest(&tx, &rx, 3) == MCP2515_TEST_TX_FAILED);
    reset_test(); regs[0x30] = 8;
    assert(MCP2515_LoopbackTest(&tx, &rx, 3) == MCP2515_TEST_TX_BUSY);
    assert(rts_count == 0);
    reset_test(); regs[CANSTAT] = 0x20;
    assert(MCP2515_LoopbackTest(&tx, &rx, 3) == MCP2515_TEST_NOT_LOOPBACK);
    reset_test(); tx.dlc = 9;
    assert(MCP2515_LoopbackTest(&tx, &rx, 3) == MCP2515_TEST_INVALID_FRAME);
    tx.dlc = 0; tx.extended = 0; tx.id = 0;
    assert(MCP2515_LoopbackTest(&tx, &rx, 3) == MCP2515_TEST_OK);
    puts("Loopback host tests passed");
    return 0;
}
