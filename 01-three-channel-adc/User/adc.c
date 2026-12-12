/* 复习标记：① 12.09 配置三路通道 
 核心结论：
	1.每次都得按下一次复位键才会更新数据
	—>ADC的持续转换模式未ENABLE，原来多通道采集也可以
 坑点：
 
 明天练习清单：
 
 
*/

#include "adc.h"

/* ADC 是 12 位右对齐，满量程 4095 → 3.3V */
#define  VREF_VOLTAGE       3.3f
#define  ADC_FULL_SCALE     4095.0f

/* 三路原始值：static 限定本文件可见，避免全局变量污染命名空间 */
static uint16_t RxBuf[ADC_CH_NUM];

/* 句柄只在本文件用，加 static 封起来（adc.h 未 extern 它们） */
static ADC_HandleTypeDef   hadc1 = {0};
static DMA_HandleTypeDef   hadc1_dma = {0};


void  ADC_Init (void)
{
hadc1.Instance = ADC1;
hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
hadc1.Init.ScanConvMode = ADC_SCAN_ENABLE;
hadc1.Init.ContinuousConvMode = ENABLE;	    //我还以为多通道的话不能采用持续转换觉得会打断采集不同通道
hadc1.Init.DiscontinuousConvMode = DISABLE ;
hadc1.Init.NbrOfConversion = ADC_CH_NUM;
hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;

HAL_ADC_Init (&hadc1 );

ADC_ChannelConfTypeDef   hadc1_channel ={0};
hadc1_channel.Channel = ADC_CHANNEL_0;
hadc1_channel.Rank = ADC_REGULAR_RANK_1;
hadc1_channel.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
HAL_ADC_ConfigChannel (&hadc1 , &hadc1_channel);

hadc1_channel.Channel = ADC_CHANNEL_1;
hadc1_channel.Rank = ADC_REGULAR_RANK_2;
hadc1_channel.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
HAL_ADC_ConfigChannel (&hadc1 , &hadc1_channel);

hadc1_channel.Channel = ADC_CHANNEL_2;
hadc1_channel.Rank = ADC_REGULAR_RANK_3;
hadc1_channel.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
HAL_ADC_ConfigChannel (&hadc1 , &hadc1_channel);


HAL_ADCEx_Calibration_Start (&hadc1 );

HAL_ADC_Start_DMA (&hadc1 , (uint32_t *)RxBuf, ADC_CH_NUM);

} 


void HAL_ADC_MspInit(ADC_HandleTypeDef* hadc)
{
 GPIO_InitTypeDef   hadc_gpio ={0};
	if(hadc -> Instance == ADC1)
	{
	__HAL_RCC_ADC1_CLK_ENABLE ();
	__HAL_RCC_GPIOA_CLK_ENABLE ();	
	__HAL_RCC_DMA1_CLK_ENABLE ();	
	

    /* PA0 -> 电位器  PA1 -> 光敏电阻  PA2 -> 热敏电阻（ADC 模拟输入）
       注意索引顺序必须与 adc.h 里的 adc_channel_t 枚举一致 */
	hadc_gpio.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2;
	hadc_gpio.Mode = GPIO_MODE_ANALOG;
	hadc_gpio.Pull = GPIO_NOPULL;
	hadc_gpio.Speed = GPIO_SPEED_FREQ_HIGH;

	HAL_GPIO_Init(GPIOA, &hadc_gpio);

    /* PA6 -> 光敏DO  PA7 -> 热敏DO：DO 是比较器输出的数字信号，
       MCU 侧必须配成输入模式。原来写成 ANALOG 是错的：
       模拟模式下数字输入被断开，读 DO 永远得到 0。
       （当前代码只用 AO 没读 DO，所以暂时没暴露；用 DO 前必须修对） */
	hadc_gpio.Pin = GPIO_PIN_6 | GPIO_PIN_7;
	hadc_gpio.Mode = GPIO_MODE_INPUT;
	hadc_gpio.Pull = GPIO_NOPULL;
	hadc_gpio.Speed = GPIO_SPEED_FREQ_HIGH;

	HAL_GPIO_Init(GPIOA, &hadc_gpio);
	
		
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



float adc_raw_to_voltage(uint16_t raw)
{
    return (float)raw / ADC_FULL_SCALE * VREF_VOLTAGE;
}