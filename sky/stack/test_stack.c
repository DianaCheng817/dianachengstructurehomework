#include "stack.h"
#include "../test.h"
#include <limits.h>
#include <string.h>
#include <time.h>

/* 11 接取、交接和退回上一层。失败时连备用位置也不能被覆盖。 */
static int rejected(TaskStack *s, int done, const int next[], int n) {
    TaskStack old = *s;
    return update_tasks(s, done, next, n) == -1 && old.size == s->size
           && !memcmp(old.data, s->data, sizeof old.data);
}

static int test_tasks(void) {
    TaskStack s = {0};
    const int north[] = {7,6};
    puts("\n  1/8 师父的嘱托，接取、查看与清空");
    EXPECT(update_tasks(&s, 0, (int[]){1}, 1) == 1);
    EXPECT(s.size == 1 && s.data[0] == 1);
    EXPECT(update_tasks(&s, 0, NULL, 0) == 1 && s.size == 1);
    EXPECT(update_tasks(&s, 1, NULL, 0) == 0 && s.size == 0);
    EXPECT(update_tasks(&s, 0, NULL, 0) == 0);

    puts("  2/8 一次收到三项嘱托，先做的在栈顶");
    EXPECT(update_tasks(&s, 0, (int[]){3,2,1}, 3) == 3);
    EXPECT(s.size == 3 && s.data[0] == 1 && s.data[1] == 2 && s.data[2] == 3);
    EXPECT(update_tasks(&s, 3, NULL, 0) == 2);
    EXPECT(update_tasks(&s, 2, NULL, 0) == 1);

    puts("  3/8 竹屋交接，换掉栈顶并保留未了心愿");
    EXPECT(update_tasks(&s, 0, (int[]){5,4}, 2) == 5);
    EXPECT(update_tasks(&s, 5, north, 2) == 7);
    EXPECT(s.size == 4 && s.data[0] == 1 && s.data[1] == 4);
    EXPECT(s.data[2] == 6 && s.data[3] == 7 && north[0] == 7 && north[1] == 6);
    EXPECT(update_tasks(&s, 7, NULL, 0) == 6);
    EXPECT(update_tasks(&s, 6, NULL, 0) == 4);

    puts("  4/8 先做眼前的事，禁止越级或重复交付");
    EXPECT(rejected(&s, 1, north, 2));
    EXPECT(rejected(&s, 6, NULL, 0));
    EXPECT(rejected(&s, -1, NULL, 0));
    EXPECT(update_tasks(&s, 4, NULL, 0) == 1);
    EXPECT(update_tasks(&s, 1, NULL, 0) == 0);
    EXPECT(rejected(&s, 1, north, 2));

    puts("  5/8 新旧任务查重，发现冲突时整次交接无效");
    s = (TaskStack){.data={14,2,51,64}, .size=4};
    EXPECT(rejected(&s, 64, (int[]){8,3,14}, 3));
    EXPECT(rejected(&s, 0, (int[]){8,3,8}, 3));
    EXPECT(rejected(&s, 64, (int[]){64}, 1));
    EXPECT(rejected(&s, 64, (int[]){17,35,51}, 3));
    EXPECT(update_tasks(&s, 64, (int[]){35,17}, 2) == 35);

    puts("  6/8 满栈可以等量交接，超出一项也不得修改");
    int ids[TASK_CAP];
    for (int i=0; i<TASK_CAP; ++i) ids[i] = TASK_CAP - i;
    s = (TaskStack){0};
    EXPECT(update_tasks(&s, 0, ids, TASK_CAP) == TASK_CAP && s.size == TASK_CAP);
    EXPECT(rejected(&s, 0, (int[]){18}, 1));
    EXPECT(rejected(&s, TASK_CAP, (int[]){18,19}, 2));
    EXPECT(update_tasks(&s, TASK_CAP, (int[]){TASK_MAX_ID}, 1) == TASK_MAX_ID);
    EXPECT(s.size == TASK_CAP && s.data[TASK_CAP-1] == TASK_MAX_ID);

    puts("  7/8 空指针、数量越界与非法编号");
    EXPECT(update_tasks(NULL, 0, NULL, 0) == -1);
    s = (TaskStack){.data={8,31}, .size=2};
    EXPECT(rejected(&s, 31, NULL, 1));
    EXPECT(rejected(&s, 31, ids, -1));
    EXPECT(rejected(&s, 31, ids, INT_MAX));
    EXPECT(rejected(&s, 31, (int[]){42,0}, 2));
    EXPECT(rejected(&s, 31, (int[]){-3,7}, 2));
    EXPECT(rejected(&s, 31, (int[]){65}, 1));

    puts("  8/8 两份行记交错更新，任务顺序由输入决定");
    TaskStack other = {0};
    for (int k=0; k<64; ++k) {
        int n = 1 + k % TASK_CAP;
        for (int i=0; i<n; ++i) ids[i] = 1 + (k*11 + i*29) % TASK_MAX_ID;
        EXPECT(update_tasks(&other, 0, ids, n) == ids[0]);
        EXPECT(update_tasks(&s, 0, NULL, 0) == 31 && s.data[0] == 8);
        for (int i=0; i<n; ++i) {
            EXPECT(other.size == n-i && other.data[n-i-1] == ids[i]);
            EXPECT(update_tasks(&other, ids[i], NULL, 0) == (i+1 < n ? ids[i+1] : 0));
        }
    }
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

static const Test cases[] = {
    {6, "stair_ways", "stairs", test_stairs},
    {7, "stair_ways_fast", "stairs_fast", test_stairs_fast},
    {11, "update_tasks", "tasks", test_tasks},
};

const Suite stack_suite = {"stack", cases, sizeof cases / sizeof cases[0]};
