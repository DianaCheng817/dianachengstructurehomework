#include "stack.h"
#include "../test.h"
#include <time.h>

static int test_book(void) {
    Book b={0};
    EXPECT(journal(&b,READ,0)==-1);
    for(int i=1;i<=21;i++) EXPECT(journal(&b,SAVE,i)==i);
    EXPECT(b.np==20 && b.past[0]==2);
    EXPECT(journal(&b,BACK,0)==20 && journal(&b,BACK,0)==19);
    EXPECT(journal(&b,READ,0)==19 && b.nf==2);
    EXPECT(journal(&b,REDO,0)==20);
    EXPECT(journal(&b,SAVE,22)==22 && b.nf==0);
    EXPECT(journal(&b,REDO,0)==22 && journal(&b,BACK,0)==20);
    return 1;
}

/* 课堂编译器用 -finstrument-functions 记录真实调用。函数再次进入且上一次
   尚未返回才是递归。普通辅助函数、多次顺序调用、注释均不会被误判。 */
#ifdef STAIR_TRACE
static void *chain[128];
static int tracing, depth, recursive;
__attribute__((no_instrument_function))
void __cyg_profile_func_enter(void *fn, void *caller) {
    (void)caller;
    if (!tracing) return;
    if (depth < 128) {
        if (!recursive)
            for (int i = 0; i < depth; ++i)
                if (chain[i] == fn) { recursive = 1; break; }
        chain[depth] = fn;
    }
    ++depth;
}
__attribute__((no_instrument_function))
void __cyg_profile_func_exit(void *fn, void *caller) {
    (void)fn; (void)caller;
    if (tracing && depth > 0) --depth;
}
#endif

static int stairs_case(int fast, int n, clock_t start) {
    int a = 1, expected = 1;
    for (int i = 2; i <= n; ++i) {
        int next = a + expected;
        a = expected;
        expected = next;
    }
#ifdef STAIR_TRACE
    tracing = 1;
#endif
    int got = fast ? stair_ways_fast(n) : stair_ways(n);
#ifdef STAIR_TRACE
    tracing = 0;
#endif
    if (fast) {
        clock_t end = clock();
        if (start == (clock_t)-1 || end == (clock_t)-1 || end < start) {
            puts("计时器不可用，无法判定耗时。");
            return 0;
        }
        if (end - start >= CLOCKS_PER_SEC) {
            printf("TLE 超时：07 累计达到 1 秒，当前 n=%d。请从小到大计算，避免重复递归。\n", n);
            return 0;
        }
    }
    if (got != expected) {
        printf("WA 答案错误：n=%d，期望 %d，得到 %d。\n", n, expected, got);
        return 0;
    }
    return 1;
}

static int test_stairs(void) {
#ifdef STAIR_TRACE
    recursive = 0;
#endif
    puts("\n  1/3 原地不动与一级台阶");
    for (int i=0; i<=1; ++i) if (!stairs_case(0,i,0)) return 0;
    puts("  2/3 两级到十五级，含客栈的十二级");
    for (int i=2; i<=15; ++i) if (!stairs_case(0,i,0)) return 0;
    puts("  3/3 调用栈与重复调用");
    if (!stairs_case(0,4,0)) return 0;
#ifdef STAIR_TRACE
    if (!recursive) {
        puts("方法不符：本题练习递归。请让函数或辅助函数递归求解，循环版留给 07。");
        return 0;
    }
#endif
    return 1;
}

static int test_stairs_fast(void) {
#ifdef STAIR_TRACE
    recursive = 0;
#endif
    clock_t start = clock();
    puts("\n  1/4 零级、一级与小规模走法");
    for (int i=0; i<=12; ++i) if (!stairs_case(1,i,start)) return 0;
    puts("  2/4 十三级至四十级");
    for (int i=13; i<=40; ++i) if (!stairs_case(1,i,start)) return 0;
    puts("  3/4 大输入与乱序调用，整组限时 1 秒");
    for (int round=0; round<16; ++round)
        for (int i=40; i>=36; --i) if (!stairs_case(1,i,start)) return 0;
    puts("  4/4 非递归检查");
    if (!stairs_case(1,3,start)) return 0;
#ifdef STAIR_TRACE
    if (recursive) {
        puts("方法不符：检测到递归调用。即使加了记忆表，07 也请改用循环。");
        return 0;
    }
#endif
    return 1;
}

static int test_plan_move(void) {
    Combo c={.mp=30};
    EXPECT(plan_move(&c,0)==0 && c.mp==30 && c.size==0);
    EXPECT(plan_move(&c,3)==1 && c.mp==35 && c.data[0].before==30);
    EXPECT(plan_move(&c,2)==1 && c.mp==28 && c.size==2 && c.data[1].move==2);
    EXPECT(plan_move(&c,0)==1 && c.mp==35 && c.size==1);
    EXPECT(plan_move(&c,0)==1 && c.mp==30 && c.size==0);
    c.mp=6;
    EXPECT(plan_move(&c,2)==0 && c.size==0 && c.mp==6);
    for(int i=0;i<COMBO_CAP;i++) EXPECT(plan_move(&c,1)==1);
    EXPECT(plan_move(&c,3)==0 && c.mp==6 && c.size==COMBO_CAP);
    return 1;
}

static int test_next_hit(void) {
    int a[]={20,29,19,30}, b[]={3,3,4,1}, out[4]={0};
    EXPECT(next_hit(a,4,out)==4 && out[0]==1 && out[1]==2 && out[2]==1 && out[3]==0);
    EXPECT(next_hit(b,4,out)==4 && out[0]==2 && out[1]==1 && out[2]==0 && out[3]==0);
    return 1;
}

static const Test cases[] = {
    {6, "stair_ways", "stairs", test_stairs},
    {7, "stair_ways_fast", "stairs_fast", test_stairs_fast},
    {13, "journal", "book", test_book},
    {22, "plan_move", "plan_move", test_plan_move},
    {23, "next_hit", "next_hit", test_next_hit},
};

const Suite stack_suite = {"stack", cases, sizeof cases / sizeof cases[0]};
