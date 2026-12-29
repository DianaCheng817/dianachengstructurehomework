#include "queue.h"
#include <math.h>
#include <stddef.h>

/* 队列。在此实现接口，可添加 static 辅助函数。-2 表示尚未完成。 */

/* 05 如影随形。rear 指向下一次写入的位置，size 单独维护以便区分空与满。 */
int enqueue(TrailQueue *q, Position pos) {
    if (q == NULL || q->size >= CAPACITY) return 0;   /* 满队拒绝覆盖 */

    q->data[q->rear] = pos;
    q->rear = (q->rear + 1) % CAPACITY;
    ++q->size;
    return 1;
}

int dequeue(TrailQueue *q, Position *pos) {
    if (q == NULL || pos == NULL || q->size <= 0) return 0;   /* 空队不改输出 */

    *pos = q->data[q->front];
    q->front = (q->front + 1) % CAPACITY;
    --q->size;
    return 1;
}
