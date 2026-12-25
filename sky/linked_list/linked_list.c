#include "linked_list.h"
#include <stdlib.h>
#include <limits.h>

/* 链表。学生在此实现接口，可添加 static 辅助函数。-2 表示尚未完成。 */

/* 01 封面选章，建立双向循环链表 */
int init_cover(ChapterMenu *menu, const int order[], int n) {
    int i;

    if (menu == NULL) return -1;

    /* 空菜单：选中项置空，返回 -1 */
    if (n <= 0) {
        menu->current = NULL;
        return -1;
    }

    /* order[i] 是从左到右第 i 个章目编号；nodes[编号] 即对应结点。
       依次接成双向循环链表：next 指向下一项，prev 指向上一项。 */
    for (i = 0; i < n; i++) {
        Chapter *node = &menu->nodes[order[i]];
        node->id = order[i];
        node->prev = &menu->nodes[order[(i + n - 1) % n]];
        node->next = &menu->nodes[order[(i + 1) % n]];
    }

    menu->current = &menu->nodes[order[0]];
    return order[0];
}

/* 01 封面选章，响应左右方向键 */
int move_cover(ChapterMenu *menu, RingOp direction) {
    Chapter *current;

    if (menu == NULL || menu->current == NULL) return -1;

    current = menu->current;
    /* LEFT 沿 prev 退一项，RIGHT 沿 next 进一项；只移动选中项 */
    menu->current = (direction == LEFT) ? current->prev : current->next;
    return menu->current->id;
}

/* 02 初得宝物。带头结点的单链表，先查找，再决定合并还是尾插。 */
int bag_add(BagNode *head, int itemId, int quantity) {
    BagNode *cur;
    BagNode *newNode;

    /* 入参校验：头指针为空、编号为负、数量非正都拒绝 */
    if (head == NULL || itemId < 0 || quantity <= 0) return 0;

    /* 先查是否已有同一编号：有则只累加数量，保留原结点与顺序 */
    cur = head->next;
    while (cur != NULL) {
        if (cur->itemId == itemId) {
            /* 数量相加溢出保护 */
            if (quantity > INT_MAX - cur->quantity) return 0;
            cur->quantity += quantity;
            return 1;
        }
        cur = cur->next;
    }

    /* 新编号：分配结点并尾插。分配失败则原链不变 */
    newNode = (BagNode *)malloc(sizeof(BagNode));
    if (newNode == NULL) return 0;
    newNode->itemId = itemId;
    newNode->quantity = quantity;
    newNode->next = NULL;

    cur = head;
    while (cur->next != NULL) cur = cur->next;
    cur->next = newNode;
    return 1;
}

/* 03 行囊用药。消耗指定数量，用完时删除并释放结点。 */
int bag_consume(BagNode *head, int itemId, int quantity) {
    BagNode *prev;
    BagNode *cur;

    /* 入参校验：头指针为空、编号为负、数量非正都拒绝 */
    if (head == NULL || itemId < 0 || quantity <= 0) return 0;

    prev = head;
    cur = head->next;
    while (cur != NULL) {
        if (cur->itemId == itemId) {
            /* 库存不足：原链不变 */
            if (cur->quantity < quantity) return 0;

            cur->quantity -= quantity;
            if (cur->quantity == 0) {
                /* 恰好用完：摘下结点并释放 */
                prev->next = cur->next;
                free(cur);
            }
            return 1;
        }
        prev = cur;
        cur = cur->next;
    }

    return 0;   /* 未找到编号 */
}

/* 09 日蚀时的声与画 */
int merge_cues(Cue pool[], int action, int sound) {
    return -2;
}

/* 12 五行符鬼轮选 */
int choose(Ring *r, RingOp op) {
    return -2;
}

/* 31 桥头辞乡，回望来路 */
int common_page(const Page pool[], int a, int b) {
    return -2;
}
