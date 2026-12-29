#ifndef COURSE_ROAD_H
#define COURSE_ROAD_H
#include <stddef.h>

/* 18 来时路。游戏保证输入合法，最多 ROAD_MAX 条记录。Summary 和 Study 已清零。 */
enum { ROAD_MAX=8192, PLACES=256, PEOPLE=128, ROAD_CHAPTERS=6, CLIPS=12, TASKS=18 };
typedef struct Event {
    int id;                 /* 时间顺序编号 0..n-1，同秒按编号排序 */
    int chapter, place;     /* 1..6，0..255 */
    int actor;              /* -1 仅表示到达，0..127 表示发言人 */
    int stay;               /* 本条到下一条的游戏秒数，末条到打开行记。旧档未知为 -1 */
    int weight, seconds;    /* 对白权重 1..100，播放 1..12 秒。到达记录两项均为 0 */
    struct Event *next;
} Event;

typedef struct {
    int order[PLACES], size;        /* 地点编号，首次到达顺序 */
    int visits[PLACES], time[PLACES]; /* 按地点编号查次数、累计秒数 */
    int count[PEOPLE], first[PEOPLE], last[PEOPLE]; /* 按人物查句数和首末事件编号 */
} Summary;

typedef struct {
    int passed;     /* 当前代码是否已通过测试，0 或 1 */
    int runs;       /* 本浏览器主动编译该题的次数，不含启动自检 */
    int firstWin;   /* 首次记录到通过是第几次，0 表示没有记录 */
} Practice;
typedef struct {
    int passed, runs, once, most; /* 通过题数、编译总数、首次即通过题数、运行最多的题号 */
} Study;

/* 1. 输入为最新在前的单链表。原地反转，返回最早的结点。不要申请、释放或复制结点。 */
Event *road_reverse(Event *head);

/* 2. 以下均只读反转后的正序链表。连续同地只算一次，离开再来另计。
   只要该地有一段时间未知，累计时间记 -1。未出现的人物和地点保留零值。 */
void road_summary(const Event *head, Summary *out);

/* 3. 每个有对白的章节先各取一句，再从剩余对白中补足至多 12 句。
   两轮都优先权重大者，同权取编号小者。按时间升序写入事件编号，返回条数。 */
int road_pick(const Event *head, int out[CLIPS]);

/* 4. 输入下标 0..17 对应第 1..18 题。首次即通过看 firstWin==1。
   运行最多的题并列取小题号，全无运行记录则 most=0。 */
void road_study(const Practice tasks[TASKS], Study *out);

/* 选做。clips 是上一步入选的 n 条对白，按时间排列。选出总时长不超过 budget
   秒且权重和最大的子集，保留每个入选章节至少一句。预算 0..90。
   按时间升序输出事件编号。返回条数，无解返回 -1，最优解任选。 */
int road_cut(const Event clips[], int n, int budget, int out[CLIPS]);
#endif
