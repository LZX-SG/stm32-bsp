/* 复习标记：① 12.06 重写 + 修坑
核心结论：
	1.USART的DMA空闲接受配置不熟悉
	->上电3步走和初始化前记捆绑+回调自拟判空闲+两个形参发文本
	2.所需的对外接口如何书写不熟悉
	->明确只需要：标志位+数组+长度+发文本 DMA空闲接收模式下
坑点：
	1.收发端的引脚模式配置是否为AF容易写错
	2.使用printf函数需要定义<stdio.h>以及勾选MicroLib
	
明天练习清单：
	1.再完成一次USART的DMA配置+发送的对外接口+printf
*/

//------------------------------------------------//

/*复习标记：① 12.07 重写
核心结论：
	1.突然对于USART和UART有点懵，为什么结构体和所有API函数前缀都是UART,但是外设基地址是USART?

坑点：
	1. 重写模块时改了回调/接口函数名，忘了同步改中断服务程序和头文件、main.c 的调用
   -> 改名前先全局搜旧名字，逐个同步
	2. __HAL_UART_GET_FLAG 要配 UART_FLAG_IDLE，不是 UART_IT_IDLE（F1 上值相同才侥幸能跑）
	3.DMA的优先级最好改为中等，避免被ADC先抢占
	4.引脚的速度改为中等合适比较快

*/


/*复习标记：① 12.07 重写
核心结论：
1. 为什么结构体/API 前缀是 UART，而 Instance 是 USART？
-> 硬件叫 USART1（USART_TypeDef，含同步能力）；HAL 按用法拆两套驱动，
   异步那套叫 UART_xxx。Instance 指定操作哪块硬件，UART_ 前缀指定用异步驱动，两者不冲突。
坑点：
1. 看到 UART_HandleTypeDef 里 Instance = USART1 别慌，不是写错了。
*/


#include "uart.h"
#include <stdio.h>

 UART_HandleTypeDef   huart1 ={0};
 DMA_HandleTypeDef    huart1_dma = {0};


#define LENGTH     64

static uint8_t RxBuf[LENGTH];
static uint8_t rx_down_flag = 0;
static uint16_t rx_len;

void USART1_Init (void)
{
huart1.Instance = USART1;
huart1.Init.BaudRate = 115200;	
huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE; 
huart1.Init.Mode = UART_MODE_TX_RX ;
huart1.Init.OverSampling = UART_OVERSAMPLING_16 ;
huart1.Init.Parity = UART_PARITY_NONE;
huart1.Init.StopBits = UART_STOPBITS_1 ;
huart1.Init.WordLength	= UART_WORDLENGTH_8B;

huart1.hdmarx = &huart1_dma;	
HAL_UART_Init (&huart1);	

__HAL_UART_CLEAR_IDLEFLAG (	&huart1 );

__HAL_UART_ENABLE_IT(	&huart1,UART_IT_IDLE);

HAL_UART_Receive_DMA (&huart1 , RxBuf,	LENGTH);
}


 void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{
  GPIO_InitTypeDef   huart1_gpio = {0};
  if(huart -> Instance == USART1 )
  {
  __HAL_RCC_USART1_CLK_ENABLE ();
  __HAL_RCC_GPIOA_CLK_ENABLE ();
  __HAL_RCC_DMA1_CLK_ENABLE ();	   
	  
  /* PA9 = USART1_TX：复用推挽输出。
     原代码只改了 Pin/Mode 却漏掉 HAL_GPIO_Init，TX 引脚根本没配置，
     所以就算调用 printf 也发不出数据。 */
  huart1_gpio.Pin = GPIO_PIN_9;
  huart1_gpio.Mode = GPIO_MODE_AF_PP;
  huart1_gpio.Pull = GPIO_NOPULL ;
  huart1_gpio.Speed	 = GPIO_SPEED_FREQ_MEDIUM;
  HAL_GPIO_Init(GPIOA, &huart1_gpio);

  /* PA10 = USART1_RX：浮空输入 */
  huart1_gpio.Pin = GPIO_PIN_10;
  huart1_gpio.Mode = GPIO_MODE_INPUT;
  huart1_gpio.Pull = GPIO_NOPULL ;
  huart1_gpio.Speed	 = GPIO_SPEED_FREQ_MEDIUM;
  HAL_GPIO_Init(GPIOA, &huart1_gpio);

  /* ★核心修复★ USART1_RX 用 DMA1_Channel5，不是 Channel1。
     DMA1_Channel1 是 ADC1 专用通道：ADC_Init() 先把它配成 ADC1->DR -> 内存，
     随后 USART1_Init() 又对同一个通道做 HAL_DMA_Init，把它改成了串口的，
     ADC 的数值就此定格 —— 这就是"LED 不实时跟随"的根本原因。 */
  huart1_dma.Instance = DMA1_Channel5;
  huart1_dma.Init.Direction	=  DMA_PERIPH_TO_MEMORY; 
  /* 按字节传输，和 uint8_t RxBuf 对齐；
     否则 CNDTR 数的是半字个数，rx_len = LENGTH - CNDTR 会算错且缓冲区溢出 */
  huart1_dma.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
  huart1_dma.Init.MemInc = DMA_MINC_ENABLE ;
  huart1_dma.Init.Mode = DMA_NORMAL ;
  huart1_dma.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE ;
  huart1_dma.Init.PeriphInc = DMA_PINC_DISABLE ;
  huart1_dma.Init.Priority = DMA_PRIORITY_MEDIUM ;
  HAL_DMA_Init (&huart1_dma);	

  

  HAL_NVIC_SetPriority (USART1_IRQn , 3 , 1);
  HAL_NVIC_EnableIRQ (USART1_IRQn);
  }
    
  
}

void uart1_idle_irq_handler (void)
{
if(__HAL_UART_GET_FLAG (&huart1 , UART_FLAG_IDLE) != RESET )
{
 __HAL_UART_CLEAR_IDLEFLAG (&huart1);
	HAL_UART_DMAStop (&huart1 );
	rx_down_flag = 1;
   rx_len = LENGTH - __HAL_DMA_GET_COUNTER (&huart1_dma);

HAL_UART_Receive_DMA (&huart1 , RxBuf,	LENGTH);
}

}

uint8_t  uart_get_falg(void)
{
return rx_down_flag ;
}

void  uart_clear_falg(void)
{
 rx_down_flag  = 0;
}


uint16_t  uart_get_rx_len(void)
{
return rx_len ;
}

uint8_t* uart_get_rx_buf(void)  
{
return RxBuf;
}

void uart1_send(uint8_t *buf, uint16_t len)
{
    HAL_UART_Transmit(&huart1, buf, len, HAL_MAX_DELAY);
}

int fputc (int ch, FILE *f)
{
HAL_UART_Transmit (&huart1 ,(uint8_t *)&ch, 1 ,HAL_MAX_DELAY );
return ch;
}
