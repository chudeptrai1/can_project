#include "sh1106.h"
#include "sh1106_font5x7.h"
#include "spi.h"
#include "systick.h"

#define SH1106_CS_MASK   (1U << SH1106_CS_PIN)
#define SH1106_DC_MASK   (1U << SH1106_DC_PIN)
#define SH1106_RES_MASK  (1U << SH1106_RES_PIN)

/* Visible coordinates for text; page 8 means the display is full. */
static uint8_t SH1106_TextColumn;
static uint8_t SH1106_TextPage;

static void SH1106_GPIO_Init(void)
{
    const uint32_t pins = SH1106_CS_MASK | SH1106_DC_MASK | SH1106_RES_MASK;
    const uint32_t mode_mask = (3U << (SH1106_CS_PIN * 2U)) |
                               (3U << (SH1106_DC_PIN * 2U)) |
                               (3U << (SH1106_RES_PIN * 2U));
    const uint32_t output_mode = (1U << (SH1106_CS_PIN * 2U)) |
                                 (1U << (SH1106_DC_PIN * 2U)) |
                                 (1U << (SH1106_RES_PIN * 2U));

    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    (void)RCC->AHB1ENR;

    /* Set idle levels BEFORE enabling outputs: CS=1, RES=1, D/C=0. */
    GPIOA->BSRR = SH1106_CS_MASK | SH1106_RES_MASK | (SH1106_DC_MASK << 16U);
    GPIOA->OTYPER &= ~pins;                       /* Push-pull. */
    GPIOA->PUPDR &= ~mode_mask;                   /* No pull-up/down. */
    GPIOA->OSPEEDR = (GPIOA->OSPEEDR & ~mode_mask) | output_mode;
    GPIOA->MODER = (GPIOA->MODER & ~mode_mask) | output_mode;
}

static void SH1106_BusDelay(void)
{
    /* Control-signal setup/hold margin at CPU clocks up to 84 MHz. */
    for (uint32_t i = 0; i < 32U; i++)
        __NOP();
}

static void SH1106_WriteBytes(uint8_t *bytes, uint32_t size, uint8_t is_data)
{
    /* Change D/C while the display is deselected. */
    GPIOA->BSRR = is_data ? SH1106_DC_MASK : (SH1106_DC_MASK << 16U);
    GPIOA->BSRR = SH1106_CS_MASK << 16U;           /* CS=0: select. */
    SH1106_BusDelay();

    /* Existing transmit routine waits for BSY=0 before returning. */
    spi1_transmit(bytes, size);

    SH1106_BusDelay();
    GPIOA->BSRR = SH1106_CS_MASK;                 /* CS=1: deselect. */
}

void SH1106_WriteCommand(uint8_t command)
{
    SH1106_WriteBytes(&command, 1U, 0U);
}

void SH1106_WriteData(uint8_t data)
{
    /* Raw RAM writes do not move the software text cursor. */
    SH1106_WriteBytes(&data, 1U, 1U);
}

static void SH1106_SetRAMCursor(uint8_t column, uint8_t page)
{
    SH1106_WriteCommand((uint8_t)(0xB0U | page));
    SH1106_WriteCommand((uint8_t)(column & 0x0FU));
    SH1106_WriteCommand((uint8_t)(0x10U | (column >> 4U)));
}

void SH1106_SetCursor(uint8_t column, uint8_t page)
{
    if (column >= SH1106_WIDTH || page >= SH1106_PAGE_COUNT)
        return;

    SH1106_SetRAMCursor((uint8_t)(column + SH1106_COLUMN_OFFSET), page);
    SH1106_TextColumn = column;
    SH1106_TextPage = page;
}

void SH1106_WriteChar(char ch)
{
    uint8_t code = (uint8_t)ch;
    uint8_t glyph[SH1106_FONT_WIDTH + SH1106_FONT_SPACING] = {0};

    /* Stop at the bottom; SetCursor() or Clear() starts text output again. */
    if (SH1106_TextPage >= SH1106_PAGE_COUNT)
        return;

    if (code == '\n')
    {
        SH1106_TextColumn = 0U;
        SH1106_TextPage++;
        return;
    }

    if (code == '\r')
    {
        SH1106_TextColumn = 0U;
        return;
    }

    /* Validate before indexing the font. This font supports printable ASCII. */
    if (code < SH1106_FONT_FIRST || code > SH1106_FONT_LAST)
        code = (uint8_t)'?';

    /* A complete character occupies 5 columns plus one blank separator. */
    if ((uint16_t)SH1106_TextColumn + sizeof(glyph) > SH1106_WIDTH)
    {
        SH1106_TextColumn = 0U;
        SH1106_TextPage++;
        if (SH1106_TextPage >= SH1106_PAGE_COUNT)
            return;
    }

    for (uint8_t i = 0U; i < SH1106_FONT_WIDTH; i++)
        glyph[i] = SH1106_Font5x7[code - SH1106_FONT_FIRST][i];

    /* The final byte stays zero to separate adjacent characters. */
    SH1106_SetRAMCursor((uint8_t)(SH1106_TextColumn + SH1106_COLUMN_OFFSET),
                       SH1106_TextPage);
    SH1106_WriteBytes(glyph, sizeof(glyph), 1U);
    SH1106_TextColumn += (uint8_t)sizeof(glyph);
}

void SH1106_WriteString(const char *s)
{
    if (s == 0)
        return;

    while (*s != '\0' && SH1106_TextPage < SH1106_PAGE_COUNT)
        SH1106_WriteChar(*s++);
}

void SH1106_Clear(void)
{
    uint8_t empty_page[SH1106_RAM_WIDTH] = {0};

    /* Clear all RAM columns, including columns outside the visible panel. */
    for (uint8_t page = 0; page < SH1106_PAGE_COUNT; page++)
    {
        SH1106_SetRAMCursor(0U, page);
        SH1106_WriteBytes(empty_page, sizeof(empty_page), 1U);
    }

    SH1106_SetCursor(0U, 0U);
}

void SH1106_Init(void)
{
    SH1106_GPIO_Init();
    spi1_init();

    /* Keep the project's SPI mode 3, 8-bit frames and MSB-first order.
     * Set all BR bits: PCLK2/64 (250 kHz at PCLK2=16 MHz).
     * At the F401's maximum PCLK2=84 MHz, SCLK is only 1.3125 MHz.
     */
    SPI1->CR1 &= ~SPI_CR1_SPE;
    SPI1->CR1 = (SPI1->CR1 & ~SPI_CR1_BR) | (5U << 3U);
    SPI1->CR1 |= SPI_CR1_SPE;                     /* Set clock idle with CS=1. */
    /* Let module power settle, then reset the controller (active low). */
    delay_ms(20);
    GPIOA->BSRR = SH1106_RES_MASK << 16U;
    delay_ms(20);
    GPIOA->BSRR = SH1106_RES_MASK;
    delay_ms(20);

    SH1106_WriteCommand(0xAE);                    /* Display off during setup. */

    /* BOTH bytes of a command/parameter pair use D/C=0. */
    SH1106_WriteCommand(0xD5);                    /* Display clock. */
    SH1106_WriteCommand(0x50);                    /* Default oscillator, /1. */
    SH1106_WriteCommand(0xA8);                    /* Multiplex ratio. */
    SH1106_WriteCommand(0x3F);                    /* 63 + 1 = 64 rows. */
    SH1106_WriteCommand(0xD3);                    /* Vertical display offset. */
    SH1106_WriteCommand(0x00);
    SH1106_WriteCommand(0x40);                    /* Start line = 0. */

    /* Typical module mapping; change if the image is mirrored. */
    SH1106_WriteCommand(0xA1);                    /* Reverse segment mapping. */
    SH1106_WriteCommand(0xC8);                    /* Reverse COM scan. */
    SH1106_WriteCommand(0xDA);                    /* COM wiring layout. */
    SH1106_WriteCommand(0x12);                    /* Alternative COM layout. */

    SH1106_WriteCommand(0x81);                    /* Contrast control. */
    SH1106_WriteCommand(0x80);                    /* Moderate/default current. */
    SH1106_WriteCommand(0xD9);                    /* Charge/discharge periods. */
    SH1106_WriteCommand(0x22);                    /* Default: 2 clocks each. */
    SH1106_WriteCommand(0xDB);                    /* VCOM deselect level. */
    SH1106_WriteCommand(0x35);                    /* Datasheet default. */
    SH1106_WriteCommand(0xAD);                    /* SH1106 DC-DC control. */
    SH1106_WriteCommand(0x8B);                    /* Enable internal pump. */

    SH1106_WriteCommand(0xA4);                    /* Display follows RAM. */
    SH1106_WriteCommand(0xA6);                    /* Normal: bit 1 lights pixel. */

    /* Reset does not guarantee blank RAM: write zeros before display-on. */
    SH1106_Clear();
    SH1106_WriteCommand(0xAF);                    /* Display on. */
    delay_ms(100);                               /* Power-on settling time. */
}

