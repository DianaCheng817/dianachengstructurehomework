#ifndef TRILOGY_SORT_H
#define TRILOGY_SORT_H
#include <stdint.h>

/* 排序与稳定分组。下标从 0 开始，输入合法，输出区容量充足，输入输出不重叠。
   未另行注明时，序列长度和树结点数最多 256。具体要求见各题。 */
typedef struct { int slots[64], size; } QuickBar;
typedef struct { int id, rounds, hp, mp; } Plan;

/* 08 听天由命。用 Fisher–Yates 洗牌法原地打乱 n 个整数，元素可重复。
   从右向左，每轮调用一次标准库 rand()，对剩余元素个数取余得到下标。
   将选中的元素与剩余区间的最后一个元素交换，允许选中末尾自己。
   剩余不足两个时停止，不再取随机数。种子由调用方初始化，函数内不调用 srand()。
   0 <= n <= 256。时间 O(n)，额外空间 O(1)。 */
void shuffle(int arr[], int n);

/* 10 用药后收拾空格。顺序表长度 size 在 0..64 之间，-1 为空，物品编号非负。原地稳定删除空位，原有效区多出的格子填 -1。
   不读取或修改原长度以外的格子。更新并返回 size。O(n) 时间、O(1) 额外空间。 */
int compact_slots(QuickBar *bar);

/* 15 药铺里谁挡住谁。按 y 从小到大输出原下标，纵坐标相等保持输入顺序，返回 n。使用插入排序。 */
int draw_order(const int y[], int n, int order[]);

/* 30 挑出最稳的胜法。按 rounds 升序、hp 降序、mp 降序稳定归并，结果写回 a。scratch 为独立的 n 个元素空间。返回 n。要求 O(n log n)，不调用 qsort。 */
int rank_plans(Plan a[], int n, Plan scratch[]);

#endif
