#include "sh1106.h"
#include "mcp2515.h"
#include "spi.h"

/* Watch these globals in the debugger; MCP2515 registers are accessed over SPI. */
volatile uint8_t g_canstat_after_reset;
volatile uint8_t g_canstat_after_loopback;
volatile uint8_t g_canstat_live;
volatile uint8_t g_canctrl_live;
volatile uint8_t g_mcp2515_loopback_ok;
volatile MCP2515_TestResult g_loopback_result;
MCP2515_Frame g_loopback_rx;
static const MCP2515_Frame loopback_tx = {
    .id = 0x123U,
    .extended = 0U,
    .rtr = 0U,
    .dlc = 8U,
    .data = {0x11U, 0x22U, 0x33U, 0x44U, 0x55U, 0x66U, 0x77U, 0x88U}
};

int main(void)
{
    // SH1106_Init();
    // SH1106_SetCursor(0, 0);
    // SH1106_WriteString("Hello STM32!\nToi la meo");
    
    // Initialize SPI
    spi1_init();

    // Reset MCP2515
    MCP2515_Reset();
    g_canstat_after_reset = MCP2515_ReadRegister(CANSTAT);
    g_canctrl_live = MCP2515_ReadRegister(CANCTRL); 

    // MCP2515 holds its state machine in reset for 128 oscillator clocks.
    for (volatile uint32_t delay = 0; delay < 100000U; ++delay) { }

    g_canstat_after_reset = MCP2515_ReadRegister(CANSTAT);

    // Test the MCP2515 in loopback mode before connecting a CAN bus.
    g_mcp2515_loopback_ok = MCP2515_SetMode(MCP2515_MODE_LOOPBACK);
    g_canstat_after_loopback = MCP2515_ReadRegister(CANSTAT);
    g_loopback_result = MCP2515_LoopbackTest(&loopback_tx, &g_loopback_rx, TIMEOUT);
    
    while(1)
    {
        // Keep polling so g_canstat_live can be watched in the debugger.
        g_loopback_result = MCP2515_LoopbackTest(&loopback_tx, &g_loopback_rx, TIMEOUT);
        for (volatile uint32_t i = 0; i < 100000U; ++i) { }

    }
    return 0;

}
