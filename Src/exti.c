#include "exti.h"

#define GPIOC_EN		(1U<<2)
#define SYSCFG_EN		(1U<<14)
#define EXTI13_PC13		(1U<<5)


void pc13_exti_init(void){
	/*Disable global interrupts*/
	__disable_irq();
	/*Enable clock access to GPIOC*/
	RCC->AHB1ENR |= GPIOC_EN;
	/*Set PC13 as input */
	GPIOC->MODER &= ~(3U<<26);
	/*Enable clock access to SYSCFG*/
	RCC->APB2ENR |= SYSCFG_EN;
	/*Select PORTC for EXTI13*/
	SYSCFG->EXTICR[3] |= EXTI13_PC13;
	/*Unmask EXTI13 */
	EXTI->IMR |= (1U<<13);
	/*Select falling edge trigger*/
	EXTI->FTSR |= (1U<<13);
	/*Enable EXTI13 line in NVIC*/
	NVIC_EnableIRQ(EXTI15_10_IRQn);
	/*Enable globals interrupts*/
	__enable_irq();
}
