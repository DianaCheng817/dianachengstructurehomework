#include "sort.h"
#include <stdlib.h>

/* 排序与稳定分组。学生在此实现接口，可添加 static 辅助函数。-2 表示尚未完成。 */

/* 08 听天由命。请自行实现 Fisher–Yates 洗牌。 */
void shuffle(int arr[], int n) {
    int k;

    if (arr == NULL || n <= 1) return;

    /* 从右向左：每轮在剩余 k+1 个元素里取一个，与末尾元素交换 */
    for (k = n - 1; k >= 1; k--) {
        int count = k + 1;
        int idx = rand() % count;
        int tmp = arr[idx];
        arr[idx] = arr[k];
        arr[k] = tmp;
    }
}

/* 10 用药后收拾空格 */
int compact_slots(QuickBar *bar) {
    return -2;
}

/* 15 药铺里谁挡住谁 */
int draw_order(const int y[], int n, int order[]) {
    return -2;
}

/* 30 挑出最稳的胜法 */
int rank_plans(Plan a[], int n, Plan scratch[]) {
    return -2;
}
