#ifndef TRILOGY_QUEUE_H
#define TRILOGY_QUEUE_H
#include <stdint.h>

/* 队列。下标从 0 开始，输入合法，输出区容量充足，输入输出不重叠。
   未另行注明时，序列长度和树结点数最多 256。具体要求见各题。 */
enum { TRAIL_CAP=64, TURN_CAP=8, EVENT_CAP=64 };
typedef struct { double x, y; } Point;
typedef struct { Point p[TRAIL_CAP]; int head, size; double length; } Trail;
typedef struct { int actor[TURN_CAP], head, size; } ActionQueue;
typedef struct { int tick, seq; } Event;
typedef struct { Event data[EVENT_CAP]; int size; } EventHeap;

/* 05 如影随形。front 指向队首，rear 指向下一次写入的位置。
   size 在 0..CAPACITY 之间，初始化时三个字段均为 0。
   成功返回 1。满时入队或空时出队返回 0，队列和输出均保持原样。
   参数指针有效。出队后不要求清除旧槽。两项操作均为 O(1)。 */
enum { CAPACITY = 64 };
typedef struct { int x, y; } Position;
typedef struct {
    Position data[CAPACITY];
    int front, rear, size;
} TrailQueue;
int enqueue(TrailQueue *q, Position pos);
int dequeue(TrailQueue *q, Position *pos);

/* 24 暗河中途存档。从队首开始复制 size 个点，允许空队列。返回点数。O(size)。 */
int save_trail(const Trail *q, Point out[TRAIL_CAP]);

/* 25 暗河跟随。队首是小雪当前采样点，队尾是靖仇上个采样点。
   至少一个点，入队前有空位。点的坐标以像素为单位，距离为欧氏距离。 */
/* 忽略与队尾相同的点。追加后，若去掉首段仍有至少 gap 的路程，
   则出队，把新的队首写入 targets，反复执行。返回写入个数。
   gap >= 0，至少留一个点。维护剩余折线长度，单次 O(1+输出数)。 */
int follow(Trail *q, Point hero, double gap, Point targets[TRAIL_CAP]);

/* 27 小雪加入战斗。队列已由教师排好，actor 编号 1 靖仇、2 小雪、3 鲛精。head 指向队首，size 为待执行数。
   enemy_hp<=0 时清空队列，返回 -1。空队列也返回 -1。否则返回队首并将 head 循环前移一格，size 减一。O(1)。 */
int next_actor(ActionQueue *q, int enemy_hp);

/* 28 铁环命中与接环。data[0..size-1] 是合法最小堆，下标从 0 开始。先按 tick 升序，平局按非负唯一序号 seq 升序。
   若最早事件 tick<=now，删除堆顶并返回其 seq，size 减一，恢复堆序。空堆或未到期返回 -1 且不改堆。
   单次 O(log n) 时间、O(1) 额外空间。 */
int pop_due(EventHeap *heap, int now);

#endif
