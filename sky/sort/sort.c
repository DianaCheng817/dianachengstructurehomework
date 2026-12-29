#include "sort.h"
#include <stdlib.h>

/* 排序与稳定分组。在此实现接口，可添加 static 辅助函数。-2 表示尚未完成。 */

/* 08 听天由命。请自行实现 Fisher–Yates 洗牌。 */
void shuffle(int arr[], int n) {
    if (arr == NULL || n <= 1) return;   /* 不足两支签不取随机数 */

    /* 从右向左，每轮对剩余元素个数取余，选中者与剩余区间末位交换 */
    for (int i = n - 1; i > 0; --i) {
        int j = rand() % (i + 1);
        int temp = arr[i];
        arr[i] = arr[j];
        arr[j] = temp;
    }
}

/* 13 谁在前面 */
int draw_order(const int y[], int n, int order[]) {
    if (order == NULL) return 0;

    for (int i = 0; i < n; ++i) order[i] = i;

    /* 直接插入排序，只有严格更高才前移，同高保持输入次序 */
    for (int i = 1; i < n; ++i) {
        int key = order[i];
        int j = i - 1;
        while (j >= 0 && y[order[j]] > y[key]) {
            order[j + 1] = order[j];
            --j;
        }
        order[j + 1] = key;
    }
    return n;
}
