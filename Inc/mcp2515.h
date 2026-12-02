#include "stm32f4xx.h"

#ifndef MCP2515_H
#define MCP2515_H

#include <stdint.h>

#define TIMEOUT     100000

#define MCP2515_RESET_CMD    0xC0U
#define MCP2515_READ_CMD     0x03U
#define MCP2515_WRITE_CMD    0x02U

#define CANCTRL  0x0F
#define CANSTAT  0x0E

#define MCP2515_MODE_NORMAL        0x00
#define MCP2515_MODE_SLEEP         0x01
#define MCP2515_MODE_LOOPBACK      0x02
#define MCP2515_MODE_LISTEN_ONLY   0x03
#define MCP2515_MODE_CONFIG        0x04

#define REQOP_MASK  0xE0
#define OPMOD_MASK  0xE0

void MCP2515_Reset(void);
uint8_t MCP2515_ReadRegister(uint8_t address);
void MCP2515_WriteRegister(uint8_t address, uint8_t data);
uint8_t MCP2515_SetMode(uint8_t mode);

#endif