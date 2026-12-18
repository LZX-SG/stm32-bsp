/*
 * 12.17 迷你调度器：从回调到任务（阶段2开门）
 * 纯 C，不依赖硬件。MinGW 实机跑通：两任务轮流打印 2 轮。
 * 编译: gcc -Wall 12.17_mini_scheduler.c -o mini_sched
 *
 * 核心：任务 = 函数指针；注册 = 装地址（运行期）；调度 = 遍历槽位挨个调用。
 * 与 12.16 CbType slot 对照：单槽位 -> 槽位数组，单次调用 -> 循环调用。
 */
#include <stdio.h>

/* 1. 任务函数类型（与 12.16 的 CbType 同一手法，参数换成 void） */
typedef void (*TaskFunc)(void);

/* 2. 任务表：一排函数指针槽位 + 名字 + 已注册数 */
#define MAX_TASKS 2
static TaskFunc  g_task_slot[MAX_TASKS];   /* 装函数地址的槽位数组 */
static const char *g_task_name[MAX_TASKS]; /* 任务名，运行期供 printf 读 */
static int g_task_count = 0;               /* 实际注册数 = 循环上界 */

/* 3. 创建任务（模拟 xTaskCreate）：把函数地址装进槽位 */
void TaskCreate(TaskFunc fn, const char *name)
{
    g_task_slot[g_task_count] = fn;        /* 运行期装地址（看到 = 就是运行期）*/
    g_task_name[g_task_count] = name;
    g_task_count++;
}

/* 4. 两个任务函数：本质就是被调度器调用的回调 */
void task_led(void)  { printf("[%s] blink\n", g_task_name[0]); }
void task_uart(void) { printf("[%s] send packet\n", g_task_name[1]); }

/* 5. 调度器：轮询挨个调用槽位里的函数 */
void scheduler_run(int rounds)
{
    for (int r = 1; r <= rounds; r++) {
        printf("--- round %d ---\n", r);
        for (int i = 0; i < g_task_count; i++) {  /* 用 count，不用 MAX_TASKS */
            g_task_slot[i]();                      /* 取出地址 + () 间接调用 */
        }
    }
}

int main(void)
{
    TaskCreate(task_led,  "LED");   /* 注册 = 装地址 */
    TaskCreate(task_uart, "UART");
    scheduler_run(2);
    return 0;
}

/* 预期输出：
 * --- round 1 ---
 * [LED] blink
 * [UART] send packet
 * --- round 2 ---
 * [LED] blink
 * [UART] send packet
 *
 * 三步闭环对应 12.16：
 *   g_task_slot[i]=fn   <-> slot = my_callback   （装地址，运行期）
 *   g_task_slot[i]()    <-> cb(data)             （间接调用，运行期）
 * 与真 FreeRTOS 的差距：优先级调度、每个任务独立栈、上下文切换、阻塞态。
 * xTaskCreate 的第一个参数 TaskFunction_t pvTaskCode 就是这里的 TaskFunc fn。 */
