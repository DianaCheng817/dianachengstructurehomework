#include "road.h"

/* 18 来时路 · 先在纸上试一遍「林径、山腰、林径」。 */
Event *road_reverse(Event *head) {
    /* TODO 1 每次改 next 之前，先留住还没处理的部分。 */
    return head;
}

void road_summary(const Event *head, Summary *out) {
    /* TODO 2 同一个地点，第一次来和再次回来要分别记什么？ */
}

int road_pick(const Event *head, int out[CLIPS]) {
    /* TODO 3 先决定选哪些句子，再决定播放顺序。 */
    return 0;
}

void road_study(const Practice tasks[TASKS], Study *out) {
    /* TODO 4 数组从 0 开始，题号从 1 开始。 */
}

int road_cut(const Event clips[], int n, int budget, int out[CLIPS]) {
    /* 选做 90 秒剪辑。不做时保留 -2。 */
    return -2;
}
