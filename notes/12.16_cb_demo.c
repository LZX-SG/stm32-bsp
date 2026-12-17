/*
 * 12.16 typedef 简化函数指针 + 注册回调最小示例
 * 纯 C，不依赖硬件。用 MinGW 编译验证通过：double:10 / add10:15
 * 编译: gcc -Wall 12.16_cb_demo.c -o cb_demo
 */
#include <stdio.h>

/* 1. 定义回调类型（typedef 起"类型别名"，不是变量）
 *    模板：typedef 返回类型 (*类型名)(形参列表);
 *    四槽位：①void 返回  ②(*类型名) ③类型名  ④(int) 形参 */
typedef void (*CbType)(int);

/* 2. "库函数"：只认槽位 cb，不认识具体回调 —— 这就是解耦 */
void library_do(CbType cb, int data)
{
    cb(data);                              /* 运行期：通过指针间接调用 */
}

/* 3. 两个可替换的回调 */
void my_callback_double(int x)
{
    printf("double: %d\n", x * 2);         /* 回调 A */
}

void my_callback_add10(int x)
{
    printf("add10: %d\n", x + 10);         /* 回调 B */
}

/* 4. main：注册 + 调用 */
int main(void)
{
    CbType slot;                           /* 声明函数指针变量 slot */
    slot = my_callback_double;             /* 运行期装地址（& 可省略）*/
    library_do(slot, 5);                   /* 输出 double: 10 */

    slot = my_callback_add10;              /* 运行期换成 B */
    library_do(slot, 5);                   /* 输出 add10: 15 */
    return 0;
}

/* 三期定位：
 *   typedef ...          -> 编译期（编译器处理完即消失）
 *   slot = my_callback   -> 运行期（赋值语句，看到 = 就是运行期）
 *   cb(data)             -> 运行期（CPU 取地址跳转）
 *
 * 回顾：FreeRTOS 的 xTaskCreate(taskFunc, ...) 传的也是这种函数指针。 */
