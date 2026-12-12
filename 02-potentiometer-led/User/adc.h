#ifndef __ADC_H
#define __ADC_H

#include "stm32f1xx_hal.h"



void ADC_Init (void);

uint16_t* adc_get_buf (void);
uint16_t adc_get_row(void);
float adc_get_row_percent (void);
#endif
