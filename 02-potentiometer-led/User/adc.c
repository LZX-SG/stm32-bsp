/* 复习标记：① 12.06 复习重写
 核心结论：
 1.配置ADC的DMA模式模板不够熟练；
	->记住参数的前缀，只有方向以及模式前缀共同点为DMA_；其余皆可利用成员变量名
 2.怀疑ADC未能实时传输新数据，误以为需要使能ADC中断配置回调函数或者DMA中断（因为只接收1位数据就传输）
	->立刻配置USART1串口实时发送数据，读取存放进数组的值
 坑点：
 1.引脚配置为模拟输入并且无上下拉！
 2.ADC的全局通用配置外+单独通道配置才是完整的流程
 
 明天练习清单：
 1.争取10min以内迅速配置完成ADC的DMA模式
 
*/
//---------------------------------------//
/* 复习标记：② 12.07 复习重写
 核心结论：
 1.DMA的内存起始基地址不清楚，误以为是直接表示某个硬件外设DMA1
 ->
 总结：
 1.ADC的Init配置速记口诀：选完对齐定顺序，两组模式加数目，最后敲定触发源
 2.对外接口要牢记，返回数值＋电压，具体依据方案来
*/

#include "adc.h"


static uint16_t RxBuf[1];



ADC_HandleTypeDef   hadc1 ={0};
DMA_HandleTypeDef   hadc1_dma = {0};


void  ADC_Init (void)
{
hadc1.Instance = ADC1;
hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
hadc1.Init.ContinuousConvMode = ENABLE;	
hadc1.Init.DiscontinuousConvMode = DISABLE ;
hadc1.Init.NbrOfConversion = 1;
hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;

HAL_ADC_Init (&hadc1 );

ADC_ChannelConfTypeDef   hadc1_channel ={0};
hadc1_channel.Channel = ADC_CHANNEL_0;
hadc1_channel.Rank = ADC_REGULAR_RANK_1;
hadc1_channel.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
HAL_ADC_ConfigChannel (&hadc1 , &hadc1_channel);

HAL_ADCEx_Calibration_Start (&hadc1 );

HAL_ADC_Start_DMA (&hadc1 , (uint32_t *)RxBuf, 1);

} 


void HAL_ADC_MspInit(ADC_HandleTypeDef* hadc)
{
 GPIO_InitTypeDef   hadc_gpio ={0};
	if(hadc -> Instance == ADC1)
	{
	__HAL_RCC_ADC1_CLK_ENABLE ();
	__HAL_RCC_GPIOA_CLK_ENABLE ();	
	__HAL_RCC_DMA1_CLK_ENABLE ();	
		
	hadc_gpio.Pin = GPIO_PIN_0 ;
	hadc_gpio.Mode = GPIO_MODE_ANALOG ;
	hadc_gpio.Pull = GPIO_NOPULL ;	
	hadc_gpio.Speed = GPIO_SPEED_FREQ_HIGH ;	
	
	HAL_GPIO_Init (GPIOA , &hadc_gpio);	
	
	/* ADC1 固定用 DMA1_Channel1：别让别的模块（尤其 USART1）也用这个通道，
	   后初始化的那个会把 DMA 配置覆盖掉，ADC 数值就不再更新 */
	hadc1_dma.Instance = DMA1_Channel1 ;
	hadc1_dma.Init.Direction = DMA_PERIPH_TO_MEMORY;	
	hadc1_dma.Init.MemDataAlignment	= DMA_MDATAALIGN_HALFWORD; 
	hadc1_dma.Init.MemInc = DMA_MINC_ENABLE;	
	hadc1_dma.Init.Mode = DMA_CIRCULAR;
	hadc1_dma.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
	hadc1_dma.Init.PeriphInc = DMA_PINC_DISABLE;
	hadc1_dma.Init.Priority = DMA_PRIORITY_MEDIUM;

	HAL_DMA_Init (&	hadc1_dma);		

	__HAL_LINKDMA (&hadc1 , DMA_Handle , hadc1_dma);
	}
	
	
	
}




uint16_t* adc_get_buf (void)
{
return RxBuf ;
}

uint16_t adc_get_row(void)
{
return RxBuf[0] ;

}

float adc_get_row_percent (void)
{
return (float )RxBuf[0] / 4095.0f * 100.0f;
}

