
#ifndef SH1106_H_
#define SH1106_H_

#include <stdint.h>

/* 128x64 module, 4-wire SPI, internal charge pump.
 * PA5 -> SCLK/D0, PA7 -> MOSI/SI/D1, common GND.
 * CS: active low chip select. D/C: 0 = command, 1 = display RAM.
 * RES: active low hardware reset. These three pins are GPIO outputs.
 * No MISO connection is required. Check the module's supply specification.
 */
#define SH1106_CS_PIN            9U  /* PA9 -> CS */
#define SH1106_DC_PIN            8U  /* PA8 -> D/C (also called A0) */
#define SH1106_RES_PIN          10U  /* PA10 -> RES/RST */

#define SH1106_WIDTH           128U
#define SH1106_HEIGHT           64U
#define SH1106_PAGE_COUNT       (SH1106_HEIGHT / 8U)
#define SH1106_RAM_WIDTH       132U

/* Common 128x64 modules use RAM columns 2..129; verify on your module. */
#define SH1106_COLUMN_OFFSET     2U

/* Uses delay_ms(), currently calibrated for a 16 MHz CPU in systick.c. */
void SH1106_Init(void);
void SH1106_WriteCommand(uint8_t command);
/* Low-level RAM write; does not advance the software text cursor. */
void SH1106_WriteData(uint8_t data);
void SH1106_Clear(void);

/* column is a visible column (0..127); page is 0..7. */
void SH1106_SetCursor(uint8_t column,
                      uint8_t page);

/* 5x7 ASCII font (' '..'~'), one blank column between characters.
 * Text is written immediately to display RAM, one page (8 pixels) per line.
 * '\n' starts the next page; '\r' returns to the beginning of the same page.
 * Text wraps at the right edge and stops at the bottom (no scrolling).
 * Unsupported bytes display '?'; UTF-8/Vietnamese glyphs are not supported.
 * Use SetCursor() or Clear() to reposition; a null string is ignored.
 */
void SH1106_WriteChar(char ch);
void SH1106_WriteString(const char *s);

#endif /* SH1106_H_ */
