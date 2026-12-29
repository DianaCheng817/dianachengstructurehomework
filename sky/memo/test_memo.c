#include "memo.h"
#include "../test.h"

static int test_memo(void) {
    static Memo book;
    static int out[MEMO_CAP];
    int r[2] = {-1, -1};
    Dialogue lines[] = {
        {0, 3, 1, "先去雷夏泽。"},
        {1, 4, 1, "神农鼎在何处？"},
        {0, 4, 1, "去找拓拔部落。"},
        {1, 4, 1, "神农鼎在何处？"},
        {2, 4, 1, "神农鼎甚重。"},
        {1, 4, 1, "已经知道了。"},
        {0, 4, 1, "启程。"},
        {1, 4, 2, "我们到了。"},
        {1, 5, 2, "神农鼎，神农鼎！"}
    };
    puts("\n  1/8 空串、部分匹配和重复前缀");
    EXPECT(memo_contains("", "") == 1 && memo_contains("", "鼎") == 0);
    EXPECT(memo_contains("雷夏泽", "") == 1 && memo_contains("雷夏泽", "夏泽") == 1);
    EXPECT(memo_contains("鼎", "神农鼎") == 0 && memo_contains("神农鼎", "神鼎") == 0);
    EXPECT(memo_contains("aaab", "aab") == 1 && memo_contains("aB", "ab") == 0);

    puts("  2/8 空表与下标零");
    out[0] = -1;
    EXPECT(memo_find(&book, -1, 0, "", out) == 0 && out[0] == -1);
    EXPECT(memo_append(&book, lines[0]) == 1 && book.size == 1);
    EXPECT(book.head[0] && book.head[0]->id == 0 && !book.head[0]->next);
    memo_context(&book, 0, r);
    EXPECT(r[0] == 0 && r[1] == 0);

    puts("  3/8 同名角色头插，保留重复对白和原文地址");
    for (int i = 1; i < 9; ++i) EXPECT(memo_append(&book, lines[i]) == 1);
    EXPECT(book.size == 9);
    for (int i = 0; i < 9; ++i) {
        Dialogue d = book.lines[i];
        EXPECT(d.speaker == lines[i].speaker && d.chapter == lines[i].chapter);
        EXPECT(d.scene == lines[i].scene && d.text == lines[i].text);
    }
    const MemoNode *p = book.head[1];
    for (int i = 0; i < 5; ++i) {
        EXPECT(p && p->id == ((int[]){8,7,5,3,1})[i]);
        p = p->next;
    }
    EXPECT(!p && book.head[2] && book.head[2]->id == 4);

    puts("  4/8 全部人物倒序、章节筛选和未命中");
    EXPECT(memo_find(&book, -1, 0, "", out) == 9);
    for (int i = 0; i < 9; ++i) EXPECT(out[i] == 8-i);
    EXPECT(memo_find(&book, -1, 4, "神农鼎", out) == 3);
    EXPECT(out[0] == 4 && out[1] == 3 && out[2] == 1);
    EXPECT(memo_find(&book, 3, 0, "", out) == 0 && out[0] == 4);

    puts("  5/8 指定人物与章节、关键词组合，每句至多一次");
    EXPECT(memo_find(&book, 1, 0, "鼎", out) == 3 && out[0] == 8);
    EXPECT(memo_find(&book, 1, 4, "神农鼎", out) == 2 && out[0] == 3 && out[1] == 1);
    EXPECT(memo_find(&book, 0, 0, "", out) == 3 && out[0] == 6 && out[2] == 0);
    EXPECT(memo_find(&book, 1, 4, "部落", out) == 0 && book.size == 9);

    puts("  6/8 回原表查看上下文，章节、场景和两句边界");
    const int bounds[][2] = {{0,0},{1,3},{1,4},{1,5},{2,6},{3,6},{4,6},{7,7},{8,8}};
    for (int i = 0; i < 9; ++i) {
        memo_context(&book, i, r);
        EXPECT(r[0] == bounds[i][0] && r[1] == bounds[i][1]);
    }

    puts("  7/8 清空后可重建，拒绝越界人物");
    memo_clear(&book);
    EXPECT(book.size == 0);
    for (int i = 0; i < MEMO_ROLES; ++i) EXPECT(!book.head[i]);
    memo_clear(&book);
    EXPECT(!memo_append(&book, (Dialogue){-1,1,0,"越界"}));
    EXPECT(!memo_append(&book, (Dialogue){MEMO_ROLES,1,0,"越界"}) && !book.size);

    puts("  8/8 最后一个人物、满表与追加失败");
    Dialogue last = {MEMO_ROLES-1,6,0,"第六章"};
    for (int i = 0; i < MEMO_CAP; ++i) EXPECT(memo_append(&book, last) == 1);
    p = book.head[last.speaker];
    EXPECT(!memo_append(&book, lines[0]) && !book.head[0] && book.size == MEMO_CAP);
    EXPECT(p && book.head[last.speaker] == p && p->id == MEMO_CAP-1);
    EXPECT(memo_find(&book, last.speaker, 6, "章", out) == MEMO_CAP);
    for (int i = 0; i < MEMO_CAP; ++i) EXPECT(out[i] == MEMO_CAP-1-i);
    memo_clear(&book);
    return 1;
}
static const Test cases[] = {
    {16, "memo_find", "memo", test_memo}
};
const Suite memo_suite = {"memo", cases, 1};
