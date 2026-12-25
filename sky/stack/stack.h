#ifndef TRILOGY_STACK_H
#define TRILOGY_STACK_H
#include <stdint.h>

/* 栈与递归。下标从 0 开始，输入合法，输出区容量充足，输入输出不重叠。
   未另行注明时，序列长度和树结点数最多 256。具体要求见各题。 */
enum { BOOK_CAP=20, COMBO_CAP=32 };
typedef struct { int past[BOOK_CAP], future[BOOK_CAP], np, nf; } Book;
typedef enum { SAVE, BACK, REDO, READ } BookOp;
typedef struct { int move, before; } MoveRecord;
typedef struct { MoveRecord data[COMBO_CAP]; int size, mp; } Combo;

/* 06 客栈十二级。每步可走一级或两级，顺序不同算不同走法。
   返回恰好走完 n 级的走法数，0 级有一种走法。0 <= n <= 15。
   用递归实现，可递归调用自己或使用递归辅助函数。 */
int stair_ways(int n);

/* 07 山路四十级。规则相同，0 <= n <= 40。保留上题的实现。
   改用非递归循环，时间 O(n)，额外空间 O(1)，整组测试限时 1 秒。
   不可调用递归函数。各次调用独立，不假定输入顺序。 */
int stair_ways_fast(int n);

/* 13 行记。教师托管快照和持久化，学生只移动正整数快照编号。
   两个栈均从下标 0 起，最后一个有效元素为栈顶。 */
/* SAVE 传入新编号，清空恢复栈，满时淘汰最旧项。BACK 至少保留一页。
   READ 只读。无效操作不改变状态。返回当前编号，空簿返回 -1。 */
int journal(Book *book, BookOp op, int id);

/* 22 撤销预选的连招。0 撤销栈顶，1 出剑，2 炎咒耗 7，3 格挡回 12，灵力 mp 范围 0..35。
   添加时在 data[size] 记录 move 和此前的 mp，更新 size 与 mp。撤销恢复上一状态。
   成功返回 1。空栈撤销、满栈添加或灵力不足均返回 0，状态不变。单次 O(1)。 */
int plan_move(Combo *combo, int move);

/* 23 下次重击还有多久。找右侧第一个严格更大值。用单调栈求下标差，无更高伤害写 0，返回 n。总时间 O(n)。 */
int next_hit(const int hits[], int n, int out[]);

#endif
