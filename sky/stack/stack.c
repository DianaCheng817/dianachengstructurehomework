#include "stack.h"
#include <stddef.h>

/* 栈与递归。在此实现接口，可添加 static 辅助函数。-2 表示尚未完成。 */

/* 06 客栈十二级。用递归求解。 */
int stair_ways(int n) {
    if (n < 0) return 0;
    if (n <= 1) return 1;                                  /* 0 级有一种走法 */
    return stair_ways(n - 1) + stair_ways(n - 2);          /* 最后一步走一级或两级 */
}

/* 07 山路四十级。另写一个非递归版本，保留上面的解法。 */
int stair_ways_fast(int n) {
    if (n < 0) return 0;

    /* 两个变量滚动，等价于斐波那契；不递归、不记忆表，O(n) 时间 O(1) 空间 */
    int prev = 1, cur = 1;
    for (int i = 2; i <= n; ++i) {
        int next = prev + cur;
        prev = cur;
        cur = next;
    }
    return cur;
}

/* 11 未了的心愿。先完成当前任务，再接取一组新嘱托。 */
int update_tasks(TaskStack *s, int done, const int next[], int n) {
    if (s == NULL) return -1;
    if (n < 0 || n > TASK_CAP) return -1;
    if (n > 0 && next == NULL) return -1;

    /* 完成动作只能作用于栈顶 */
    int pop = 0;
    if (done != 0) {
        if (s->size <= 0 || s->data[s->size - 1] != done) return -1;
        pop = 1;
    }
    if (s->size - pop + n > TASK_CAP) return -1;           /* 接取后超容量 */

    /* 编号表：原栈与新嘱托都不能重复，号段 1..TASK_MAX_ID */
    int used[TASK_MAX_ID + 1] = {0};
    for (int i = 0; i < s->size; ++i) {
        if (s->data[i] < 1 || s->data[i] > TASK_MAX_ID || used[s->data[i]]) return -1;
        used[s->data[i]] = 1;
    }
    for (int i = 0; i < n; ++i) {
        if (next[i] < 1 || next[i] > TASK_MAX_ID) return -1;
        if (used[next[i]]) return -1;                       /* 含本次刚完成的编号 */
        used[next[i]] = 1;
    }

    /* 校验全部通过才真正改动：先弹出，再按"先做在后"的顺序压栈 */
    if (pop) --s->size;
    for (int i = n - 1; i >= 0; --i) s->data[s->size++] = next[i];

    return s->size > 0 ? s->data[s->size - 1] : 0;
}
