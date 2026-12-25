#ifndef TRILOGY_LINKED_LIST_H
#define TRILOGY_LINKED_LIST_H
#include <stddef.h>

/* 链表。下标从 0 开始，输入合法，输出区容量充足，输入输出不重叠。
   未另行注明时，序列长度和树结点数最多 256。具体要求见各题。 */
enum { CHAPTERS=4, ELEMENTS=5 };
typedef struct Chapter {
    int id;
    struct Chapter *prev, *next;
} Chapter;
typedef struct {
    Chapter nodes[CHAPTERS];
    Chapter *current;
} ChapterMenu;
typedef struct { int tick, next; } Cue;
typedef struct {
    int prev[ELEMENTS], next[ELEMENTS], current, count;
    int removed[ELEMENTS], top;
} Ring;
typedef enum { LEFT, RIGHT, EXCLUDE, RESTORE } RingOp;
typedef struct { int scene, prev; } Page;

/* 01 封面选章。0 起、1 承、2 转、3 结。order 给出从左到右的章目编号，互不重复。
   在 menu 自带的 nodes 中建双向循环链表，编号 i 使用 nodes[i]，其 id 为 i。
   选中首项并返回其编号。n 在 0..4 之间，空菜单时 current 为 NULL，返回 -1。
   单项的左右指针都指向自身。允许在同一菜单上重新建环。O(n)，无需分配内存。 */
int init_cover(ChapterMenu *menu, const int order[], int n);

/* 01 方向键。只会传入 LEFT 或 RIGHT。沿 prev 或 next 移动一步，只修改 current。
   返回选中章目的编号，空菜单返回 -1。单次 O(1)。 */
int move_cover(ChapterMenu *menu, RingOp direction);

/* 02 初得宝物。head 是不存放物品的头结点，空表满足 head->next == NULL。
   已有编号只累加数量，保留原结点与顺序。新编号用 malloc 分配一个结点并尾插。
   成功返回 1。空指针、负编号、非正数量、数量溢出或分配失败返回 0，原链不变。
   结点由调用方在使用完后释放。时间 O(n)，额外空间 O(1)。 */
typedef struct BagNode {
    int itemId, quantity;
    struct BagNode *next;
} BagNode;
int bag_add(BagNode *head, int itemId, int quantity);

/* 03 行囊用药。带头结点的单链表，物品编号唯一，数量均为正数。
   足量时扣除指定数量，恰好用完则摘下结点并 free，返回 1。
   头指针为空、编号为负、数量非正、未找到或数量不足时返回 0，原链不变。
   不修改头结点数据，不重建链表。时间 O(n)，额外空间 O(1)。 */
int bag_consume(BagNode *head, int itemId, int quantity);

/* 09 日蚀时的声与画。两条不相交的静态链表按 tick 升序。头和 next 都是数组下标，-1 为空。同刻动作在前，各链内部稳定。仅改 next，返回新头。O(n) 时间，O(1) 额外空间。 */
int merge_cues(Cue pool[], int action, int sound);

/* 12 山脚试符。教师初始化双向环，数组下标就是结点编号。LEFT 沿 prev 走一步，RIGHT 沿 next 走一步。
   EXCLUDE 将当前项摘下并压入 removed，top 表示已摘下的项数。随后向右移，至少留一项。
   RESTORE 按后进先出顺序恢复原位并选中它。count 表示环上剩余项数，始终满足 count+top==ELEMENTS。
   空撤销或无法排除时保持原状。返回当前编号。每个操作 O(1)。 */
int choose(Ring *r, RingOp op);

/* 31 桥头辞乡，回望来路。a、b 为两份行记的最新页下标，prev 指向更早的一页，-1 为空。两链均无环，可共享后缀。
   返回沿 prev 找到的首个共同结点下标。相同 scene 不等于同一页。无交点返回 -1。
   不改链，O(m+n) 时间、O(1) 额外空间。 */
int common_page(const Page pool[], int a, int b);

#endif
