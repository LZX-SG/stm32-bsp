#ifndef ADC_H
#define ADC_H

#include "stm32f1xx_hal.h"

/* 三路 ADC 通道数量，同时是 raw 缓冲区长度 */
#define ADC_CH_NUM    3

/* 通道索引：给 RxBuf 的下标起名字，避免裸写 RxBuf[0]/[1]/[2] 搞混顺序 */
typedef enum
{
    ADC_CH_POT = 0,    /* PA0 电位器 */
    ADC_CH_LIGHT,      /* PA1 光敏 */
    ADC_CH_TEMP,       /* PA2 热敏 */
} adc_channel_t;

void ADC_Init(void);
uint16_t* adc_get_buf(void);
float adc_raw_to_voltage(uint16_t raw);

#endif
