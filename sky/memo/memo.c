#include "memo.h"

/* 16 往事如烟。接口、结构体和边界条件见 memo.h。 */

/* 追加记录：原文只借用不复制，索引结点头插到该人物的链上（头即最新）。 */
int memo_append(Memo *book, Dialogue line) {
    if (book == NULL) return 0;
    if (book->size >= MEMO_CAP) return 0;                       /* 满表 */
    if (line.speaker < 0 || line.speaker >= MEMO_ROLES) return 0;  /* 人物越界 */

    MemoNode *node = (MemoNode *)malloc(sizeof *node);
    if (node == NULL) return 0;                                 /* 分配失败，原表不变 */

    book->lines[book->size] = line;                             /* 重复对白也保留 */
    node->id = book->size;
    node->next = book->head[line.speaker];
    book->head[line.speaker] = node;
    ++book->size;
    return 1;
}

/* 手写 BF 子串匹配：空关键词匹配任意文本，匹配区分大小写。 */
int memo_contains(const char *text, const char *word) {
    if (text == NULL || word == NULL) return 0;
    if (word[0] == '\0') return 1;

    for (const char *start = text; *start != '\0'; ++start) {
        const char *a = start;
        const char *b = word;
        while (*a != '\0' && *b != '\0' && *a == *b) {
            ++a;
            ++b;
        }
        if (*b == '\0') return 1;
    }
    return 0;
}

/* speaker 为 -1 走原表倒序，否则沿该人物的链（已经是新到旧）。 */
int memo_find(const Memo *book, int speaker, int chapter, const char *word, int out[]) {
    if (book == NULL || word == NULL || out == NULL) return 0;

    int count = 0;

    if (speaker == -1) {
        for (int i = book->size - 1; i >= 0; --i) {
            const Dialogue *line = &book->lines[i];
            if (chapter != 0 && line->chapter != chapter) continue;
            if (memo_contains(line->text, word)) out[count++] = i;
        }
        return count;
    }

    if (speaker < 0 || speaker >= MEMO_ROLES) return 0;
    for (const MemoNode *p = book->head[speaker]; p != NULL; p = p->next) {
        const Dialogue *line = &book->lines[p->id];
        if (chapter != 0 && line->chapter != chapter) continue;
        if (memo_contains(line->text, word)) out[count++] = p->id;
    }
    return count;
}

/* 前后各取至多两句，章节或场景一变就停。 */
void memo_context(const Memo *book, int id, int range[2]) {
    if (range == NULL) return;
    range[0] = range[1] = id;
    if (book == NULL || id < 0 || id >= book->size) return;

    const Dialogue *center = &book->lines[id];

    for (int i = id - 1, taken = 0; i >= 0 && taken < 2; --i) {
        if (book->lines[i].chapter != center->chapter ||
            book->lines[i].scene != center->scene) break;
        range[0] = i;
        ++taken;
    }
    for (int i = id + 1, taken = 0; i < book->size && taken < 2; ++i) {
        if (book->lines[i].chapter != center->chapter ||
            book->lines[i].scene != center->scene) break;
        range[1] = i;
        ++taken;
    }
}

void memo_clear(Memo *book) {
    if (book == NULL) return;

    for (int i = 0; i < MEMO_ROLES; ++i) {
        MemoNode *p = book->head[i];
        while (p != NULL) {
            MemoNode *next = p->next;
            free(p);
            p = next;
        }
        book->head[i] = NULL;
    }
    book->size = 0;
}
