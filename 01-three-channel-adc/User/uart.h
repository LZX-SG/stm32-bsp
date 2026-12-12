#ifndef __UART_H
#define __UART_H

#include "stm32f1xx_hal.h"

void USART1_Init (void);
void uart1_idle_irq_handler (void);
uint8_t* uart_get_rx_buf(void)  ;
uint16_t  uart_get_rx_len(void);
uint8_t  uart_get_falg(void);
void  uart_clear_falg(void);
void uart1_send(uint8_t *buf, uint16_t len);


extern  UART_HandleTypeDef   huart1;
#endif
