#include "spi.h"

#define SPI_EN		(1U<<12)
#define GPIOA_EN	(1U<<0)
#define SR_TXE		(1U<<1)
#define SR_RXNE		(1U<<0)
#define SR_BSY		(1U<<7)

void spi1_init(void)
{
	spi1_gpio_init();
	spi1_config();
}

void spi1_gpio_init(void){
	/*Enable clock access to GPIOA*/
	RCC->AHB1ENR |= GPIOA_EN;

	/*Set PA5, 6, 7 mode to alternate function*/
	GPIOA->MODER |= (2U<<(5*2)) |
				   	(2U<<(6*2)) |
				 	(2U<<(7*2));

	/*Set PA5, 6, 7 alternate function type to SPI11 (AF05)*/
	GPIOA->AFR[0] |= (5U<<20) |
					 (5U<<24) |
					 (5U<<28);
}

void spi1_config(void){
	/*Enable clock access to SPI1*/
	RCC->APB2ENR |= SPI_EN;

	//Set clock to fPCLK/4
	SPI1->CR1 &= ~(3U<<3);
	SPI1->CR1 |= (1U<<3);

	//Enable full duplex
	SPI1->CR1 &= ~(1U<<10);

	//Set mode to MASTER
	SPI1->CR1 |= (1U<<2);

	//Set CPOL to 1 and CPHA to 1
	SPI1->CR1 |= (1U<<1);
	SPI1->CR1 |= (1U<<0);

	//Set MSB first
	SPI1->CR1 &= ~(1U<<7);

	//Set 8 bit data
	SPI1->CR1 &= ~(1U<<11);

	//Set SSM and SSI = 1
	SPI1->CR1 |= (1U<<8);
	SPI1->CR1 |= (1U<<9);


}

void spi1_transmit(uint8_t *data, uint32_t size){
	//Enable SPI module
	SPI1->CR1 |= (1U<<6);
	uint32_t i = 0;
	uint8_t tmp;

	while(i<size){

		//Wait until TXE is set
		while(!(SPI1->SR & SR_TXE));

		//Write the data to the data register
		SPI1->DR = data[i];
		i++;
	}

	//Wait until TXE is set
	while(!(SPI1->SR & SR_TXE));

	//Wait for BUSY flag to reset
	while((SPI1->SR & SR_BSY));

	//Clear OVR flag
	tmp = SPI1->DR;
	tmp = SPI1->SR;
}

void spi1_receive(uint8_t *data, uint32_t size){
	//Enable SPI module
	SPI1->CR1 |= (1U<<6);
	while(size){
		//Send dummy data
		SPI1->DR = 0;

		//Wait for RXNE to be set
		while(!(SPI1->SR & SR_RXNE));

		//Read data from data register
		 *data++ = (uint8_t)SPI1->DR;
		size--;
	}
}

uint8_t spi1_transfer(uint8_t tx_data)
{
	while(!(SPI1->SR & SR_TXE));

	*(__IO uint8_t *)&SPI1->DR = tx_data;

	while(!(SPI1->SR & SR_RXNE));

	return 	*(__IO uint8_t *)&SPI1->DR;
}

void cs_enable(void)
{
	GPIOA->ODR &= ~(1U<<9);
}

void cs_disable(void)
{
	GPIOA->ODR |= (1U<<9);
}
