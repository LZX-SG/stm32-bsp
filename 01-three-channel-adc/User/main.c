/* 复习标记：① 12.09 初写 
核心结论：
1. "模拟值计算"指哪两步？
-> ①raw→电压：V = raw/4095×3.3（三路通用）；②电压→物理量（三路各不同）。
2. 三路第二段的差别？
-> 电位器=V/3.3×100%；光敏只定性(V低=光强)；热敏=电压→电阻→温度三步。
-----复审
1. 什么是"魔数"，为什么要消灭它？
-> RxBuf[0]/[1]/[2] 裸下标几天后分不清谁是谁；用枚举命名，代码自解释。
2. 为什么电压换算函数只能有一份？
-> 同一功能两处定义，改一处漏一处；归到 adc 模块、头文件声明、别处调用。
3. DO 引脚该配什么模式？
-> DO 是数字输出，MCU 侧配 GPIO_MODE_INPUT；配 ANALOG 会断开数字输入，读出永远0。
4. 为什么 ADC 时钟要单独配？
-> F103 的 ADC 上限 14MHz，默认 PCLK2/2=36MHz 是超频，精度打折；
   用 HAL_RCCEx_PeriphCLKConfig 配 PCLK2/6=12MHz。
5. 为什么配置代码要放在 HAL_RCC_ClockConfig 之后？
-> ADC 时钟从 PCLK2 分频而来，得先有配好的 PCLK2，分频才有正确输入。


坑点：
1. V=raw/4095×3.3 的前提是模块VDD与ADC参考电压都是3.3V。
2. 非阻塞定时判断用 >=，用 == 卡精确差值会永远错过。
3. 光敏没有精确lux公式，热敏的B值手册没给，别自己编。
-----复审
1. 从别的工程复制模块，函数名常与头文件声明对不上，调用时才暴露。
2. 全局变量不 extern 就该加 static 封装。
3. F103 的 ADC 时钟上限 14MHz，PCLK2/2=36MHz 是超频，精度打折。
4. 外设专属时钟用 RCC_PeriphCLKInitTypeDef + HAL_RCCEx_ 系列函数，不是普通 ClockConfig。
5. 删了磁盘上的源文件，还要检查 Keil 工程里有没有残留引用。


明天练习清单：
1. 闭卷写出 V=raw/4095×3.3，并解释4095和3.3各从哪来。
2. 推导热敏 RT1 = 10K×V/(3.3−V) 这一步。
-----复审
1. 闭卷给 RxBuf 三路定义枚举索引，并改 printf 调用。
2. 说出 hadc1 加 static 的理由，以及什么时候不能加（需要 extern 时）。
3. 独立写出 ADC 时钟配成 12MHz 的那段 HAL_RCCEx 配置。
4. 闭卷写出 ADC 配成 12MHz 的那 3 行，并说明为什么选 DIV6 不是 DIV2。
5. 说出 HAL_RCC_OscConfig / HAL_RCC_ClockConfig / HAL_RCCEx_PeriphCLKConfig 三者先后次序的理由。


*/

#include "stm32f1xx_hal.h"
#include "main.h"
#include "adc.h"
#include "uart.h"
#include <stdio.h>      /* printf 重定向到 USART1（fputc 在 uart.c 里实现） */


void SystemClock_Config(void);

#define     UART_TIME_TRANS         200


static uint32_t  last_tick = 0;


int main(void)
{

 
  HAL_Init();


  SystemClock_Config();



  ADC_Init ();
  USART1_Init ();

  /* ADC 缓冲区地址固定，取一次即可，不必每次循环都调 adc_get_buf() */
  uint16_t* adc_buf = adc_get_buf();
	
	
  
	
 
 
  while (1)
  {
	  /* 用 >= 而不是 ==：== 要求 tick 差值精确等于 200，一旦主循环某次
	     稍微超时（比如 201）就永远错过，串口再也不打印。>= 保证一定触发。 */
	  if(HAL_GetTick () - last_tick >= UART_TIME_TRANS)
	  {
	  last_tick = HAL_GetTick();
	  /* 用枚举索引代替裸数字，一眼看出哪路是哪路，打印顺序不会搞反 */
	  printf("\r\n电位器 raw=%4d V=%.2f | 光敏 raw=%4d V=%.2f | 热敏 raw=%4d V=%.2f",
	         adc_buf[ADC_CH_POT],  adc_raw_to_voltage(adc_buf[ADC_CH_POT]),
	         adc_buf[ADC_CH_LIGHT],adc_raw_to_voltage(adc_buf[ADC_CH_LIGHT]),
	         adc_buf[ADC_CH_TEMP], adc_raw_to_voltage(adc_buf[ADC_CH_TEMP]));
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
  *            ADC Clock                      = PCLK2/6 = 12MHz (F1 上限 14MHz)
  * @param  None
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_ClkInitTypeDef    clkinitstruct = {0};
  RCC_OscInitTypeDef    oscinitstruct = {0};
  RCC_PeriphCLKInitTypeDef adc_clkinitstruct = {0};
  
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

  /* ADC 专属时钟：APB2=72MHz，若不单独分频，ADC 默认取 PCLK2/2=36MHz，
     而 F103 的 ADC 工作时钟上限是 14MHz —— 超频会导致采样精度下降、读数漂移。
     这里配成 PCLK2/6 = 12MHz，既低于上限又尽量快。
     注意：必须在 HAL_RCC_ClockConfig 之后调用，因为分频源是刚配好的 PCLK2。 */
  adc_clkinitstruct.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  adc_clkinitstruct.AdcClockSelection    = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&adc_clkinitstruct) != HAL_OK)
  {
    /* Initialization Error */
    while(1);
  }
}


