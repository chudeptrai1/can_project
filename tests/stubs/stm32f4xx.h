#ifndef TEST_STM32F4XX_H
#define TEST_STM32F4XX_H
#include <stdint.h>
typedef struct { uint32_t SR; } TestSPI;
extern TestSPI test_spi;
#define SPI1 (&test_spi)
#endif
