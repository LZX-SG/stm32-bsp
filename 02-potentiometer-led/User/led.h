#ifndef __LED_H
#define __LED_H

#include "stm32f1xx_hal.h"

void LED_Init (void);

void LED_ALL_ON(void);
void LED_ALL_OFF(void);
void led_swtich_on (float ccr_percent);
uint8_t led_calc_level(float ccr_percent);   /* 新增：算当前档位，供串口打印用 */
#endif
