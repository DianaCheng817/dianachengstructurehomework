#include "linked_list.h"
#include <stdlib.h>
#include <limits.h>

/* 链表。在此实现接口，可添加 static 辅助函数。-2 表示尚未完成。 */

/* 01 封面选章，建立双向循环链表 */
int init_cover(ChapterMenu *menu, const int order[], int n) {
    if (menu == NULL || n < 0 || n > CHAPTERS) return -1;
    if (n == 0) {
        menu->current = NULL;
        return -1;
    }
    if (order == NULL) return -1;

    /* 打乱顺序时，编号 i 仍固定使用 nodes[i]，只是左右邻居按 order 连 */
    for (int i = 0; i < n; ++i) {
        int id = order[i];
        if (id < 0 || id >= CHAPTERS) return -1;
        menu->nodes[id].id = id;
        menu->nodes[id].prev = &menu->nodes[order[(i + n - 1) % n]];
        menu->nodes[id].next = &menu->nodes[order[(i + 1) % n]];
    }
    menu->current = &menu->nodes[order[0]];
    return order[0];
}

/* 01 封面选章，响应左右方向键 */
int move_cover(ChapterMenu *menu, RingOp direction) {
    if (menu == NULL || menu->current == NULL) return -1;
    menu->current = direction == LEFT ? menu->current->prev : menu->current->next;
    return menu->current ? menu->current->id : -1;
}

/* 02 初得宝物。带头结点的单链表，先查找，再决定合并还是尾插。 */
int bag_add(BagNode *head, int itemId, int quantity) {
    if (head == NULL || itemId < 0 || quantity <= 0) return 0;

    /* 已有编号：只累加数量，保留原结点与顺序 */
    for (BagNode *cur = head->next; cur != NULL; cur = cur->next) {
        if (cur->itemId != itemId) continue;
        if (cur->quantity > INT_MAX - quantity) return 0;   /* 数量溢出，原链不变 */
        cur->quantity += quantity;
        return 1;
    }

    BagNode *node = (BagNode *)malloc(sizeof *node);
    if (node == NULL) return 0;
    node->itemId = itemId;
    node->quantity = quantity;
    node->next = NULL;

    BagNode *tail = head;
    while (tail->next != NULL) tail = tail->next;
    tail->next = node;
    return 1;
}

/* 03 行囊用药。消耗指定数量，用完时删除并释放结点。 */
int bag_consume(BagNode *head, int itemId, int quantity) {
    if (head == NULL || itemId < 0 || quantity <= 0) return 0;

    BagNode *prev = head;
    BagNode *cur = head->next;
    while (cur != NULL) {
        if (cur->itemId == itemId) {
            if (cur->quantity < quantity) return 0;       /* 库存不足，原链不变 */
            cur->quantity -= quantity;
            if (cur->quantity == 0) {                     /* 恰好用完，摘链释放 */
                prev->next = cur->next;
                free(cur);
            }
            return 1;
        }
        prev = cur;
        cur = cur->next;
    }
    return 0;
}

/* 10 保存游戏进度。复制人物状态和整条行囊链表，失败时保留原存档。 */
int save_game(SaveSlot *slot, const GameState *current) {
    if (slot == NULL || current == NULL) return 0;

    /* 先按顺序复制出新链；中途失败就整条撤销，旧存档一点不动 */
    BagNode *head = NULL, *tail = NULL;
    for (const BagNode *src = current->bag.next; src != NULL; src = src->next) {
        BagNode *node = (BagNode *)malloc(sizeof *node);
        if (node == NULL) {
            while (head != NULL) {
                BagNode *next = head->next;
                free(head);
                head = next;
            }
            return 0;
        }
        node->itemId = src->itemId;
        node->quantity = src->quantity;
        node->next = NULL;
        if (tail != NULL) tail->next = node;
        else head = node;
        tail = node;
    }

    /* 复制成功才释放旧档的数据结点（内嵌头结点不动） */
    BagNode *old = slot->state.bag.next;
    while (old != NULL) {
        BagNode *next = old->next;
        free(old);
        old = next;
    }

    slot->state = *current;
    slot->state.bag.next = head;
    slot->used = 1;
    return 1;
}

/* 14 并肩作战 */
int merge_cues(Cue pool[], int action, int sound) {
    if (pool == NULL) return -1;
    if (action == -1) return sound;
    if (sound == -1) return action;

    /* 先定新头：同刻动作优先 */
    int head, tail;
    if (pool[action].tick <= pool[sound].tick) {
        head = tail = action;
        action = pool[action].next;
    } else {
        head = tail = sound;
        sound = pool[sound].next;
    }

    while (action != -1 && sound != -1) {
        if (pool[action].tick <= pool[sound].tick) {
            pool[tail].next = action;
            tail = action;
            action = pool[action].next;
        } else {
            pool[tail].next = sound;
            tail = sound;
            sound = pool[sound].next;
        }
    }

    /* 剩下的一整段直接接上，只改 next，不动 tick */
    pool[tail].next = action != -1 ? action : sound;
    return head;
}
