#include "stm32f4xx.h"

#define SYSTICK_LOAD_VALUE			16000
#define CTRL_EN						(1U<<0)
#define CTRL_CLKSRC					(1U<<2)
#define CTRL_COUNTFLAG				(1U<<16)

void delay_ms(int delay){
	/*Configure systick*/
	/*Reload with number of clock per milisecond*/
	SysTick->LOAD = SYSTICK_LOAD_VALUE - 1;
	/*Clear systick current value register*/
	SysTick->VAL = 0;
	/*Enable systick and select internal clksrc*/
	SysTick->CTRL = CTRL_EN | CTRL_CLKSRC;

	for(int i=0; i<delay; i++){
		/*Wait until the COUNTERFLAG is set */

		while(!(SysTick->CTRL & CTRL_COUNTFLAG)){}
	}
	SysTick->CTRL = 0;
}
