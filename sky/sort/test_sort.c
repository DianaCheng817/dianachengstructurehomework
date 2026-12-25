#include "sort.h"
#include "../test.h"

#include <stdlib.h>

/* 每次用本机的标准库重放同一个种子。不同平台的 rand 序列可以不同。
   用相反的顺序撤销预期交换，检查是否恢复输入，保留学生输出供后续检查。 */
static int run_shuffle(int a[], int n, unsigned seed) {
    int original[256], restored[256], draws[256];
    int rounds = n > 0 ? n - 1 : 0;
    for (int k = 0; k < n; ++k) original[k] = a[k];
    srand(seed);
    for (int k = 0; k < rounds; ++k) draws[k] = rand();
    int next = rand();
    int following = rand();

    srand(seed);
    shuffle(a, n);
    if (rand() != next || rand() != following) {
        printf("  期望 n=%d 时调用 rand() %d 次。检查循环边界，不要在函数里调用 srand()。\n",
               n, rounds);
        return 0;
    }
    for (int k = 0; k < n; ++k) restored[k] = a[k];
    for (int k = rounds - 1; k >= 0; --k) {
        int count = n - k;
        int index = draws[k] % count;
        int temp = restored[index];
        restored[index] = restored[count - 1];
        restored[count - 1] = temp;
    }
    for (int k = 0; k < n; ++k) {
        if (restored[k] != original[k]) {
            printf("  期望每轮只在剩余位置中取余选签，允许选中末尾。请检查 n=%d 时的下标和交换。\n", n);
            return 0;
        }
    }
    return 1;
}

/* 逐个核对固定种子，不以某一次是否改变顺序或排列出现的频率判分。 */
static int small_shuffles(int n, int target) {
    int seen[256] = {0}, total = 0;
    for (unsigned trial = 1; trial <= 1024 && total < target; ++trial) {
        int a[] = {0, 1, 2, 3};
        EXPECT(run_shuffle(a, n, trial * 2654435761u));
        int code = 0;
        for (int k = 0; k < n; ++k) code = code * 4 + a[k];
        if (!seen[code]) {
            seen[code] = 1;
            ++total;
        }
    }
    printf("  本机固定种子覆盖了 %d / %d 种排列。\n", total, target);
    return 1;
}

static int test_shuffle(void) {
    puts("\n  1/5 空表与单支签，无需取随机数");
    int guard[] = {91, 32, 97};
    EXPECT(run_shuffle(guard + 1, 0, 73) && run_shuffle(guard + 1, 1, 31));
    EXPECT(guard[0] == 91 && guard[1] == 32 && guard[2] == 97);
    puts("  2/5 两支签，允许原位保留，也可以交换");
    EXPECT(small_shuffles(2, 2));
    puts("  3/5 四支签，逐一核对不同种子的洗牌结果");
    EXPECT(small_shuffles(4, 24));
    puts("  4/5 药铺六支签，重复值和边界保护");
    for (unsigned seed = 1; seed <= 32; ++seed) {
        int shop[] = {0, 1, 2, 3, 4, 5};
        EXPECT(run_shuffle(shop, 6, seed));
    }
    int lots[] = {-19, 8, -1, 6, 2, 2, 3, -10, 0, 9, 0, 8, 11, 104};
    EXPECT(run_shuffle(lots + 1, 12, 981));
    EXPECT(lots[0] == -19 && lots[13] == 104);
    puts("  5/5 256 个元素，连续调用时重新确定范围");
    int data[256];
    for (int i = 0; i < 256; ++i) data[i] = 300 - i;
    EXPECT(run_shuffle(data, 256, 37));
    EXPECT(run_shuffle(data, 256, 2026));
    return 1;
}

static int test_compact_slots(void) {
    QuickBar a={{4,-1,0,-1,2,99},5}, b={{-1,-1},2};
    EXPECT(compact_slots(&a)==3 && a.size==3);
    EXPECT(a.slots[0]==4 && a.slots[1]==0 && a.slots[2]==2);
    EXPECT(a.slots[3]==-1 && a.slots[4]==-1 && a.slots[5]==99);
    EXPECT(compact_slots(&a)==3 && compact_slots(&b)==0 && b.size==0);
    EXPECT(compact_slots(&b)==0);
    return 1;
}

static int test_draw_order(void) {
    int y[]={5,3,5}, out[3]={0};
    EXPECT(draw_order(y,3,out)==3 && out[0]==1 && out[1]==0 && out[2]==2);
    EXPECT(draw_order(y,0,out)==0);
    return 1;
}

static int test_rank_plans(void) {
    Plan a[]={{9,2,80,7},{1,2,80,7},{7,1,40,3},{8,2,80,20},{5,2,90,0}}, tmp[5];
    EXPECT(rank_plans(a,5,tmp)==5);
    EXPECT(a[0].id==7 && a[1].id==5 && a[2].id==8 && a[3].id==9 && a[4].id==1);
    EXPECT(rank_plans(a,0,tmp)==0);
    return 1;
}

static const Test cases[] = {
    {8, "shuffle", "shuffle", test_shuffle},
    {10, "compact_slots", "compact_slots", test_compact_slots},
    {15, "draw_order", "draw_order", test_draw_order},
    {30, "rank_plans", "rank_plans", test_rank_plans},
};

const Suite sort_suite = {"sort", cases, sizeof cases / sizeof cases[0]};
