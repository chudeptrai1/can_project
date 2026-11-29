#include "stm32f4xx.h"

#ifndef SPI_H_
#define SPI_H_

#define SR_BSY		(1U<<7)


void spi1_init(void);
void spi1_gpio_init(void);
void spi1_config(void);
void spi1_transmit(uint8_t *data, uint32_t size);
void spi1_receive(uint8_t *data, uint32_t size);
uint8_t spi1_transfer(uint8_t tx_data);
void cs_enable(void);
void cs_disable(void);


#endif /* SPI_H_ */
