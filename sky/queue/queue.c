#include "queue.h"
#include <math.h>
#include <stddef.h>

/* 队列。学生在此实现接口，可添加 static 辅助函数。-2 表示尚未完成。 */

/* 05 如影随形 */
int enqueue(TrailQueue *q, Position pos) {
    if (q == NULL || q->size >= CAPACITY) return 0;

    q->data[q->rear] = pos;
    q->rear = (q->rear + 1) % CAPACITY;
    q->size++;
    return 1;
}

int dequeue(TrailQueue *q, Position *pos) {
    if (q == NULL || pos == NULL || q->size == 0) return 0;

    *pos = q->data[q->front];
    q->front = (q->front + 1) % CAPACITY;
    q->size--;
    return 1;
}

/* 24 暗河中途存档 */
int save_trail(const Trail *q, Point out[TRAIL_CAP]) {
    return -2;
}

/* 25 小雪跟过暗河弯道 */
int follow(Trail *q, Point hero, double gap, Point targets[TRAIL_CAP]) {
    return -2;
}

/* 27 小雪加入战斗 */
int next_actor(ActionQueue *q, int enemy_hp) {
    return -2;
}

/* 28 铁环命中与接环 */
int pop_due(EventHeap *heap, int now) {
    return -2;
}
