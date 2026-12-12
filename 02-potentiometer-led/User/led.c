/* 复习标记：① 12.06 初写 + 8 档扩展
核心结论：
	1.多个引脚配置的函数不知道怎么写比较简洁易懂？
	->采用宏定义集中定义引脚及其端口
	2.依据参数的占空比来控制LED的亮灭步骤过于冗余且不符合目的要求
	->形参在函数内部再添加一个变量来存储，采用if语句来书写执行代码
坑点：
	1.分组启动的LED注意看是否同属于一个GPIO端口
	2.宏定义判断条件最好加上()
	3.每次点亮LED前将LED全部关闭

明天练习清单：
	1.设计档位判断条件+输出档位信息+根据档位打开对应的LED
*/

//---------------------------------------------------//

/* 复习标记：② 12.07 闭卷重写，抓出2个致命bug
 核心结论：
	1.边界条件怎么写才不漏？
	-> 上界用 <= 100.0，写成 < 100.0 会让 100% 无档位可落。
	2.函数所有 if 都不满足时怎么办？
	-> 非 void 函数必须兜底 return 0，否则返回未定义值，LED 乱亮。
	3.宏里引用的变量从哪来？
	-> 宏是文本替换，变量名必须在作用域内存在；要么加中间变量，要么宏里直接写形参(推荐）。
	4.浮点数后面加 f 有什么用？
	-> 指定字面量按 float 存储，不加 f 默认是 double。
	5. 为什么嵌入式里要加 f？
	-> STM32F103 无硬件 FPU，double 靠软件模拟；加 f 避免隐式提升成 double，代码更快。
坑点：
	1.分组启动的LED注意看是否同属于一个GPIO端口
	2.宏定义判断条件最好加上()
	3.每次点亮LED前将LED全部关闭
	4. 带小数点的字面量默认是 double，不是 float。
	5. float 与 double 比较会触发隐式类型提升，在 F103 上变慢。
	6. 12.5 这类二进制能精确表示的值，加 f 不影响精度；0.1 这类才涉及精度陷阱。

明天练习清单：
1. 闭卷写出常见后缀表：f / U / L / UL 分别对应什么类型。
2. 把自己的代码里所有浮点数宏的字面量加上 f。

*/
#include "led.h"

#define LED_UP_5_PIN      GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6
#define LED_UP_5_PORT     GPIOA
#define LED_DOWN_3_PIN    GPIO_PIN_10|GPIO_PIN_0|GPIO_PIN_1
#define LED_DOWN_3_PORT   GPIOB

/* 8 颗灯 = 8 档，每档 100/8 = 12.5%；
   阈值沿用你原来的“宏定义”风格，字面量统一加 f（F103 无硬件 FPU） */
#define LED_DECIDE_ON_1   ((ccr_percent > 0.0f)   && (ccr_percent < 12.5f))
#define LED_DECIDE_ON_2   ((ccr_percent >= 12.5f) && (ccr_percent < 25.0f))
#define LED_DECIDE_ON_3   ((ccr_percent >= 25.0f) && (ccr_percent < 37.5f))
#define LED_DECIDE_ON_4   ((ccr_percent >= 37.5f) && (ccr_percent < 50.0f))
#define LED_DECIDE_ON_5   ((ccr_percent >= 50.0f) && (ccr_percent < 62.5f))
#define LED_DECIDE_ON_6   ((ccr_percent >= 62.5f) && (ccr_percent < 75.0f))
#define LED_DECIDE_ON_7   ((ccr_percent >= 75.0f) && (ccr_percent < 87.5f))
#define LED_DECIDE_ON_8   ((ccr_percent >= 87.5f) && (ccr_percent <= 100.0f))


void LED_Init (void)
{
	GPIO_InitTypeDef GPIO_InitType;
	
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();
	GPIO_InitType.Pin = LED_DOWN_3_PIN;
	GPIO_InitType.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitType.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(LED_DOWN_3_PORT , &GPIO_InitType);
	

	
	GPIO_InitType.Pin = LED_UP_5_PIN;
	GPIO_InitType.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitType.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(LED_UP_5_PORT , &GPIO_InitType);
	

	

	
}

void LED_ALL_ON(void)
{
HAL_GPIO_WritePin (LED_UP_5_PORT , LED_UP_5_PIN , GPIO_PIN_SET );

HAL_GPIO_WritePin (LED_DOWN_3_PORT , LED_DOWN_3_PIN , GPIO_PIN_SET );
}

void LED_ALL_OFF(void)
{
HAL_GPIO_WritePin (LED_UP_5_PORT , LED_UP_5_PIN , GPIO_PIN_RESET );

HAL_GPIO_WritePin (LED_DOWN_3_PORT , LED_DOWN_3_PIN , GPIO_PIN_RESET );
}


/* 单独算档位：main.c 串口打印直接复用，现在返回 0~8 */
uint8_t led_calc_level(float ccr_percent)
{
	if (LED_DECIDE_ON_1) return 1;
	if (LED_DECIDE_ON_2) return 2;
	if (LED_DECIDE_ON_3) return 3;
	if (LED_DECIDE_ON_4) return 4;
	if (LED_DECIDE_ON_5) return 5;
	if (LED_DECIDE_ON_6) return 6;
	if (LED_DECIDE_ON_7) return 7;
	if (LED_DECIDE_ON_8) return 8;
	return 0;          /* 0% 或异常值：全灭 */
}

void led_swtich_on (float ccr_percent)
{
	uint8_t level = led_calc_level(ccr_percent);

	/* 每次刷新先把两组灯都关掉，再按档位点亮，避免旧状态残留 */
	HAL_GPIO_WritePin(LED_UP_5_PORT,   LED_UP_5_PIN,   GPIO_PIN_RESET);
	HAL_GPIO_WritePin(LED_DOWN_3_PORT, LED_DOWN_3_PIN, GPIO_PIN_RESET);

	/* 逐级点亮：档位 n 亮前 n 颗。
	   下面 8 行的先后顺序就是爱心的点亮次序，想换顺序直接调换行即可 */
	if (level >= 1) HAL_GPIO_WritePin(LED_UP_5_PORT,   GPIO_PIN_2,  GPIO_PIN_SET);
	if (level >= 2) HAL_GPIO_WritePin(LED_UP_5_PORT,   GPIO_PIN_3,  GPIO_PIN_SET);
	if (level >= 3) HAL_GPIO_WritePin(LED_UP_5_PORT,   GPIO_PIN_4,  GPIO_PIN_SET);
	if (level >= 4) HAL_GPIO_WritePin(LED_UP_5_PORT,   GPIO_PIN_5,  GPIO_PIN_SET);
	if (level >= 5) HAL_GPIO_WritePin(LED_UP_5_PORT,   GPIO_PIN_6,  GPIO_PIN_SET);
	if (level >= 6) HAL_GPIO_WritePin(LED_DOWN_3_PORT, GPIO_PIN_10, GPIO_PIN_SET);
	if (level >= 7) HAL_GPIO_WritePin(LED_DOWN_3_PORT, GPIO_PIN_0,  GPIO_PIN_SET);
	if (level >= 8) HAL_GPIO_WritePin(LED_DOWN_3_PORT, GPIO_PIN_1,  GPIO_PIN_SET);
}
