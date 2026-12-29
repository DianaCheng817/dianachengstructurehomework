#include "sort.h"
#include "../test.h"

#include <stdlib.h>
#include <limits.h>

/* 每次用本机的标准库重放同一个种子。不同平台的 rand 序列可以不同。
   用相反的顺序撤销预期交换，检查是否恢复输入，保留原始输出供后续检查。 */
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

/* 按人物原下标验收。坐标、输出前后哨兵、每个下标的唯一性都要保留。 */
static int expect_order(const int input[], int n) {
    int y[256], buf[258], used[256]={0};
    for (int i=0;i<n;i++) y[i]=input[i];
    for (int i=0;i<n+2;i++) buf[i]=-17;
    int *out=buf+1;
    int count=draw_order(y,n,out);
    if (count!=n) {
        printf("  期望返回人物数 %d，实际返回 %d。\n",n,count);
        return 0;
    }
    EXPECT(buf[0]==-17 && buf[n+1]==-17);
    for (int k=0;k<n;k++) {
        int i=out[k];
        if (y[k]!=input[k] || i<0 || i>=n || used[i]) {
            puts("  期望 y 保持原样，order 中每个人的下标恰好出现一次。"); return 0;
        }
        used[i]=1;
        if (!k) continue;
        int prev=out[k-1];
        if (input[prev]>input[i] || (input[prev]==input[i] && prev>i)) {
            printf("  期望下标 %d 在 %d 前面。比较脚底高度，同高时保留原有顺序。\n",i,prev);
            return 0;
        }
    }
    return 1;
}

static int test_draw_order(void) {
    int y[256]={0};
    puts("\n  1/7 枫林初遇，同伴前后交错");
    EXPECT(expect_order((int[]){420,380,460},3));
    puts("  2/7 空画面与独自行走");
    EXPECT(expect_order(y,0) && expect_order(y,1));
    puts("  3/7 同高的两位同伴不能换位");
    EXPECT(expect_order((int[]){420,380,460,380},4));
    puts("  4/7 覆盖三人交叉、并排、同时重合的所有相对位置");
    for (int i=0;i<27;i++)
        EXPECT(expect_order((int[]){i/9,(i/3)%3,i%3},3));
    puts("  5/7 有负坐标的场景，不能用坐标作下标或相减比较");
    EXPECT(expect_order((int[]){INT_MAX,-5,0,INT_MIN,INT_MAX,0},6));
    puts("  6/7 256 人逆序后再排已排序画面");
    for (int i=0;i<256;i++) y[i]=255-i;
    EXPECT(expect_order(y,256));
    for (int i=0;i<256;i++) y[i]=i;
    EXPECT(expect_order(y,256));
    puts("  7/7 连续帧，大量同高人物，检查输入和输出边界");
    for (int frame=0;frame<8;frame++) {
        for (int i=0;i<256;i++) y[i]=(i*73+frame*i*i)%17;
        EXPECT(expect_order(y,256-frame));
    }
    return 1;
}

static const Test cases[] = {
    {8, "shuffle", "shuffle", test_shuffle},
    {13, "draw_order", "draw_order", test_draw_order},
};

const Suite sort_suite = {"sort", cases, sizeof cases / sizeof cases[0]};
