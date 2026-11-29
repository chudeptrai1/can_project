

#ifndef ADC_H_
#define ADC_H_

#include <stdint.h>

void start_conversion(void);
void pa1_adc_init(void);
uint32_t adc_read(void);

#endif /* ADC_H_ */
