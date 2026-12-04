#include "stm32f4xx.h"

#ifndef MCP2515_H
#define MCP2515_H

#include <stdint.h>

#define TIMEOUT     100000

#define MCP2515_RESET_CMD    0xC0U
#define MCP2515_READ_CMD     0x03U
#define MCP2515_WRITE_CMD    0x02U
#define MCP2515_BIT_MODIFY_CMD  0x05U

#define CANCTRL  0x0F
#define CANSTAT  0x0E

#define MCP2515_MODE_NORMAL        0x00
#define MCP2515_MODE_SLEEP         0x01
#define MCP2515_MODE_LOOPBACK      0x02
#define MCP2515_MODE_LISTEN_ONLY   0x03
#define MCP2515_MODE_CONFIG        0x04

#define REQOP_MASK  0xE0
#define OPMOD_MASK  0xE0

typedef struct
{
    uint32_t id;
    uint8_t extended; /* 0: 11-bit ID, 1: 29-bit ID */
    uint8_t rtr;      /* 0: data frame, 1: remote frame */
    uint8_t dlc;
    uint8_t data[8];
} MCP2515_Frame;

typedef enum
{
    MCP2515_TEST_OK = 0,
    MCP2515_TEST_INVALID_FRAME,
    MCP2515_TEST_NOT_LOOPBACK,
    MCP2515_TEST_TX_BUSY,
    MCP2515_TEST_TX_FAILED,
    MCP2515_TEST_TX_TIMEOUT,
    MCP2515_TEST_ABORT_TIMEOUT,
    MCP2515_TEST_RX_TIMEOUT,
    MCP2515_TEST_FRAME_MISMATCH
} MCP2515_TestResult;

void MCP2515_Reset(void);
uint8_t MCP2515_ReadRegister(uint8_t address);
void MCP2515_WriteRegister(uint8_t address, uint8_t data);
/* Use only on registers that support BIT MODIFY.
 * Mask bit 1: write the corresponding data bit; mask bit 0: keep unchanged.
 */
void MCP2515_BitModify(uint8_t address, uint8_t mask, uint8_t data);
uint8_t MCP2515_SetMode(uint8_t mode);

/* Exclusive, synchronous loopback test using TXB0 and either RX buffer.
 * Device must already be in Loopback; no initialization is performed here.
 * Discards old RX frames and temporarily bypasses RX filters, then restores them.
 * poll_limit bounds each TX/RX/abort polling phase (not milliseconds).
 * SPI transfer itself remains blocking. rx must be distinct from tx.
 * After argument validation, rx is zeroed; it holds the frame if one was read.
 */
MCP2515_TestResult MCP2515_LoopbackTest(const MCP2515_Frame *tx,
                                      MCP2515_Frame *rx,
                                      uint32_t poll_limit);

#endif
