#ifndef COURSE_MEMO_H
#define COURSE_MEMO_H
#include <stdlib.h>
#include <string.h>

/* 16 往事如烟 · 行记中的对白检索。由游戏提供初始化为 {0} 的表。
   记录按时间从早到晚到达。人物 0..MEMO_ROLES-1，章节 1..6，场景为非负整数。
   text 是借用的 UTF-8 字符串，清表前一直有效，不要复制、修改或释放原文。 */
enum { MEMO_CAP = 4096, MEMO_ROLES = 128 };
typedef struct {
    int speaker, chapter, scene;
    const char *text;
} Dialogue;

typedef struct MemoNode {
    int id;                       /* lines 的下标，从 0 开始 */
    struct MemoNode *next;        /* 同一人物更早的记录 */
} MemoNode;

typedef struct {
    Dialogue lines[MEMO_CAP];
    int size;
    MemoNode *head[MEMO_ROLES];   /* 人物编号直接寻址，每人一条单链表 */
} Memo;

/* 尾部追加记录，并为它分配一个结点头插到人物链。重复对白也要保留。
   成功返回 1。满表、人物越界或分配失败返回 0，原表不变。O(1)。 */
int memo_append(Memo *book, Dialogue line);

/* 精确子串匹配，空关键词匹配任意文本。匹配返回 1，否则 0。
   可用 strstr，推荐手写 BF。KMP 选做。字符串均非 NULL，区分大小写。 */
int memo_contains(const char *text, const char *word);

/* speaker 为 -1 时倒序扫描，否则只沿该人物的链查询。chapter 为 0 表示全部。
   先筛章节，再用 memo_contains 查原文。out 容量充足，按新到旧写下标，
   每条对白最多一次，返回命中条数。不得改表，未命中不写 out。 */
int memo_find(const Memo *book, int speaker, int chapter, const char *word, int out[]);

/* id 合法。在原始顺序表中向前、向后各取至多两句，遇到不同章节或场景立即停。
   不受人物和关键词筛选限制。将包含 id 的闭区间写入 range[0] 和 range[1]。 */
void memo_context(const Memo *book, int id, int range[2]);

/* 释放全部索引结点，清空各表头，size 归零。空表也可调用。 */
void memo_clear(Memo *book);
#endif
