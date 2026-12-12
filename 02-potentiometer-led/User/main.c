/* 复习标记：① 12.06 初写 
核心结论：
	1.状态机的书写流程不够熟悉
	->确定流程+初始化结构体+状态更替
	2.如何调用USART串口来发送数据也不够熟悉
	->学会封装好函数接口直接在main.c中调用printf
	3.非阻塞延时来执行函数（如发送数）不够熟练
	->1变量+宏周期时间
坑点：
	1.对于变量的定义未加上static
	2.main.c中需要再包含一下<stdio.h> 因为未在uart.h中包含
	

	
明天练习清单：
	1.定义参数+状态机+非阻塞延时发送文本
*/

//---------------------------------------------------------//

/*复习标记：① 12.07 复习 
核心结论：
	1.在定义变量花了些时间
	—>优先明确需求，确定状态机流程，然后就知道需要定义哪些参数了
	2.发送文本的占位符不太确定如何定义
	-> 格式是 %[宽度][.精度]类型；类型看变量类型（整数%d、浮点%f）；
   宽度填该数值最长几位数，用来对齐；%% 输出百分号本身。

坑点：
1. switch 里每个 case 的 break 会跳出整个 switch，break 之后的语句永远不可达
   -> 非状态相关的代码（如定时打印）必须写在 switch 外面
2. printf 宽度是"最小宽度"，数值超长不会被截断；%% 才是输出百分号本身
3. 状态机每个 case 都要交代下一个状态，否则卡死在某个状态出不来
4. 占位符个数必须和后面传的变量个数一一对应，顺序靠位置不靠名字。
5. 类型符必须匹配变量类型，用 %d 打印 float 会显示乱码。
*/



#include "stm32f1xx_hal.h"
#include "main.h"
#include "led.h"
#include "adc.h"
#include "uart.h"
#include <stdio.h>      /* printf 重定向到 USART1（fputc 在 uart.c 里实现） */


#define PRINT_PERIOD_MS   200     /* 串口打印周期（ms），非阻塞 */

static uint16_t adc_row;
static float adc_ccr;
static uint8_t adc_level;
static uint32_t last_print_tick = 0;


typedef enum
{
TURN_DECIDE = 0,
TURN_ON	
}ADC_TURN_STATE_t;


void SystemClock_Config(void);


int main(void)
{

 
  HAL_Init();


  SystemClock_Config();


  LED_Init ();
  ADC_Init ();
  USART1_Init ();	
	
	
  LED_ALL_OFF();
	
  /* 修复：局部变量必须显式给初值，否则栈上随机值会让状态机乱跳 */
  ADC_TURN_STATE_t adc_state = TURN_DECIDE;
 	 
 
  while (1)
  {
	  
  adc_row = adc_get_row();
  adc_ccr = adc_get_row_percent ();
  adc_level = led_calc_level(adc_ccr);     /* 供打印用，和点灯逻辑同源 */
	  
  switch (adc_state)
  {
	  case   TURN_DECIDE:
		  if(adc_ccr != 0.0f )
			  adc_state = TURN_ON ;
		  else
			  led_swtich_on(adc_ccr);        /* 归零时也要刷新，把灯全关 */
			break;
		  
	  case TURN_ON:   
		  led_swtich_on (adc_ccr);
	   adc_state = TURN_DECIDE;
			  break ;
	    
		 
		 default :
			adc_state = TURN_DECIDE ;
			break;
  }	  
  
  /* 非阻塞定时打印：用 SysTick 的 HAL_GetTick()，不用 HAL_Delay，
     否则又退回"阻塞导致不实时"的老问题 */
  if (HAL_GetTick() - last_print_tick >= PRINT_PERIOD_MS)
  {
	  last_print_tick = HAL_GetTick();
	  printf("ADC=%4d  Percent=%5.1f%%  Level=%d\r\n",
	         adc_row, adc_ccr, adc_level);
  }
  
  }
}

/**
  * @brief  System Clock Configuration
  *         The system Clock is configured as follow : 
  *            System Clock source            = PLL (HSE)
  *            SYSCLK(Hz)                     = 72000000
  *            HCLK(Hz)                       = 72000000
  *            AHB Prescaler                  = 1
  *            APB1 Prescaler                 = 2
  *            APB2 Prescaler                 = 1
  *            HSE Frequency(Hz)              = 8000000
  *            HSE PREDIV1                    = 1
  *            PLLMUL                         = 9
  *            Flash Latency(WS)              = 2
  * @param  None
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_ClkInitTypeDef clkinitstruct = {0};
  RCC_OscInitTypeDef oscinitstruct = {0};
  
  /* Enable HSE Oscillator and activate PLL with HSE as source */
  oscinitstruct.OscillatorType  = RCC_OSCILLATORTYPE_HSE;
  oscinitstruct.HSEState        = RCC_HSE_ON;
  oscinitstruct.HSEPredivValue  = RCC_HSE_PREDIV_DIV1;
  oscinitstruct.PLL.PLLState    = RCC_PLL_ON;
  oscinitstruct.PLL.PLLSource   = RCC_PLLSOURCE_HSE;
  oscinitstruct.PLL.PLLMUL      = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&oscinitstruct)!= HAL_OK)
  {
    /* Initialization Error */
    while(1);
  }

  /* Select PLL as system clock source and configure the HCLK, PCLK1 and PCLK2 
     clocks dividers */
  clkinitstruct.ClockType = (RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2);
  clkinitstruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  clkinitstruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  clkinitstruct.APB2CLKDivider = RCC_HCLK_DIV1;
  clkinitstruct.APB1CLKDivider = RCC_HCLK_DIV2;  
  if (HAL_RCC_ClockConfig(&clkinitstruct, FLASH_LATENCY_2)!= HAL_OK)
  {
    /* Initialization Error */
    while(1);
  }
}


