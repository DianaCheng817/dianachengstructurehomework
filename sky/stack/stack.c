#include "stack.h"

/* 栈与递归。学生在此实现接口，可添加 static 辅助函数。-2 表示尚未完成。 */

/* 06 客栈十二级。用递归求解。 */
int stair_ways(int n) {
    /* f(0)=1：原地不动算一种；f(1)=1：只能走一级 */
    if (n <= 1) return 1;
    /* 最后一步走一级或两级，分别从 n-1、n-2 级走来 */
    return stair_ways(n - 1) + stair_ways(n - 2);
}

/* 07 山路四十级。另写一个非递归版本，保留上面的解法。 */
int stair_ways_fast(int n) {
    int prev2 = 1;   /* f(0) */
    int prev1 = 1;   /* f(1) */
    int i;

    if (n <= 1) return 1;
    for (i = 2; i <= n; i++) {
        int cur = prev2 + prev1;
        prev2 = prev1;
        prev1 = cur;
    }
    return prev1;
}

/* 13 石碑前再存一页 */
int journal(Book *book, BookOp op, int id) {
    return -2;
}

/* 22 撤销预选的连招 */
int plan_move(Combo *combo, int move) {
    return -2;
}

/* 23 下次重击还有多久 */
int next_hit(const int hits[], int n, int out[]) {
    return -2;
}
