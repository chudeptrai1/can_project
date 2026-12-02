#include "mcp2515.h"
#include "spi.h"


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



