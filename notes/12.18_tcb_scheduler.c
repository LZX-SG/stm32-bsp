#include <stdio.h>

/* 任务函数类型：带 void* 参数（对比 12.17 的无参 TaskFunc）*/
typedef void (*TaskFunc)(void *param);

/* TCB 任务控制块：把任务的全部信息打包成一个结构体 */
typedef struct {
    TaskFunc func;         /* 任务入口       -> xTaskCreate 的 pvTaskCode */
    const char *name;      /* 任务名         -> pcName */
    void *param;           /* 任务参数       -> pvParameters */
    int priority;          /* 优先级         -> uxPriority */
} TCB;

#define MAX_TASKS 4
static TCB g_tcb[MAX_TASKS];
static int g_task_count = 0;

/* 创建任务：对照 xTaskCreate 的核心参数（栈深度/句柄迷你模型暂不实现）*/
void TaskCreate(TaskFunc fn, const char *name, void *param, int priority)
{
    TCB *t = &g_tcb[g_task_count];             /* 取当前槽位地址 */
    t->func = fn;                              /* 装地址 = 注册（运行期）*/
    t->name = name;
    t->param = param;
    t->priority = priority;
    g_task_count++;
}

/* 任务函数：用 void* 参数，同一个函数能服务不同对象 */
void task_blink(void *param)
{
    const char *who = (const char *)param;     /* void* 强转；%s 要地址，传 who 不加 * */
    printf("[%s] blink\n", who);
}

void task_report(void *param)
{
    int *p = (int *)param;                     /* 强转后仍是 int* 指针 */
    printf("[report] value=%d\n", *p);         /* %d 要值，解引用 *p */
}

/* 调度器：按优先级降序调用（数值越大优先级越高，简化版）*/
void scheduler_run(int rounds)
{
    for (int r = 1; r <= rounds; r++) {
        printf("--- round %d ---\n", r);
        /* 选择排序：高优先级任务排到前面 */
        for (int i = 0; i < g_task_count; i++) {
            for (int j = i + 1; j < g_task_count; j++) {
                if (g_tcb[j].priority > g_tcb[i].priority) {
                    TCB tmp = g_tcb[i]; g_tcb[i] = g_tcb[j]; g_tcb[j] = tmp;
                }
            }
        }
        for (int i = 0; i < g_task_count; i++) {
            g_tcb[i].func(g_tcb[i].param);     /* 取出 func + param，间接调用 */
        }
    }
}

int main(void)
{
    int sensor = 25;                           /* 传给 task_report 的数据（改成99会打印99）*/
    TaskCreate(task_blink,  "LED",  "LED1",  1);
    TaskCreate(task_report, "UART", &sensor, 2);   /* 优先级2>1，先跑 */
    scheduler_run(2);
    return 0;
}
