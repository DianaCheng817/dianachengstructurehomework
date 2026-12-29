#ifndef TRILOGY_LINKED_LIST_H
#define TRILOGY_LINKED_LIST_H
#include <stddef.h>

/* 链表。下标从 0 开始，输入合法，输出区容量充足，输入输出不重叠。
   未另行注明时，序列长度和树结点数最多 256。具体要求见各题。 */
enum { CHAPTERS=4 };
typedef enum { LEFT, RIGHT } RingOp;
typedef struct Chapter {
    int id;
    struct Chapter *prev, *next;
} Chapter;
typedef struct {
    Chapter nodes[CHAPTERS];
    Chapter *current;
} ChapterMenu;
typedef struct { int tick, next; } Cue;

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

/* 10 保存游戏进度。游戏管理 SaveSlot slots[SAVE_COUNT] 和磁盘读写。
   scene 是地图编号，stage 是剧情进度，seconds 是游玩秒数。bag 是内嵌的头结点。
   空槽 used=0，state 已清零。非空槽独立拥有原来的行囊数据结点。 */
enum { SAVE_COUNT = 5 };
typedef struct {
    int scene, stage, dir, hp, mp;
    double x, y;
    unsigned seconds;
    BagNode bag;
} GameState;
typedef struct { int used; GameState state; } SaveSlot;

/* 将 current 存入选中的 slot，成功将 used 置 1，返回 1。
   按原顺序深拷贝所有物品，逐个动态分配新结点。不能修改当前进度或共享结点。
   成功覆盖时释放旧数据结点，不释放内嵌头结点。参数为空或分配失败返回 0，
   清理本次分配的结点，保留旧存档。输入链合法无环、互不相交，物品数量为正。
   时间 O(新链长度 + 旧链长度)，除新存档外额外空间 O(1)。 */
int save_game(SaveSlot *slot, const GameState *current);

/* 14 并肩作战。pool 中有两条按 tick（毫秒）非递减排列的静态单链表，共 0 到 256 个有效结点。
   action、sound 分别为动作链和音效链的头下标。next 也是下标，-1 代表空。
   两链合法、不相交，结点下标不一定连续。按时间合并，同刻动作优先，各链内部保持原顺序。
   只改两条链中结点的 next，不能移动结点或改 tick。返回新头下标，空链返回 -1。
   例 动作 2(0) → 0(930)，音效 1(0) → 3(880)，合并为 2 → 1 → 3 → 0 → -1。
   时间 O(n)，额外空间 O(1)。 */
int merge_cues(Cue pool[], int action, int sound);

#endif
