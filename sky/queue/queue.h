#ifndef TRILOGY_QUEUE_H
#define TRILOGY_QUEUE_H
#include <stdint.h>

/* 队列。下标从 0 开始，输入合法，输出区容量充足，输入输出不重叠。
   未另行注明时，序列长度和树结点数最多 256。具体要求见各题。 */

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

#endif
