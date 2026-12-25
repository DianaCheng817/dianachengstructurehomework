#ifndef TRILOGY_TREE_H
#define TRILOGY_TREE_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* 树。下标从 0 开始，输入合法，输出区容量充足，输入输出不重叠。
   未另行注明时，序列长度和树结点数最多 256。具体要求见各题。 */
enum { MOVES=3 };
typedef struct TreeNode {
    int value;
    struct TreeNode *left, *right;
} TreeNode;
typedef enum { TODO, DONE, IN_ORDER, TOGETHER } GoalKind;
typedef struct { GoalKind kind; int count, child[8]; } Goal;
typedef struct { int child[MOVES], won; } Turn;

/* 04 昆仑镜 · 镜纹解封。每个结点的 value 是一个符文编号，NULL 表示缺枝。
   判断整棵树左右是否互为镜像。分叉位置和符文值都要匹配，空树和单结点对称。
   不得修改或释放输入结点。要求 O(n) 时间。 */
bool is_symmetric(TreeNode *root);

/* 11 冰丝前的嘱托。TODO 和 DONE 为叶，IN_ORDER 仅展开首个未完成子项，TOGETHER 展开全部未完成子项。
   完成叶不输出，组的所有子项都完成才算完成。按子结点顺序输出可做叶的下标，返回数量。O(n)。 */
int next_goals(const Goal tree[], int root, int out[]);

/* 26 洞口授术。合法树，根的父下标为 -1。learned 为 0 或 1。输出未学的祖先下标，由根向下，返回数量。O(树高)。 */
int prerequisites(const int parent[], const int learned[], int target, int out[]);

/* 29 战斗推演。教师提供结算后的树，根为 0，孩子依次为剑、炎、挡。
   -1 表示不可选。胜利立即成为叶，未胜的叶可能是预演到期或落败。
   深度不超过 8，根未胜。不同招序即不同方案，结点编号不保证按层排列。 */
/* out[i] 统计以第 i 招起手的制胜序列数。返回总数。O(结点数)。 */
int victories(const Turn tree[], int out[MOVES]);

#endif
