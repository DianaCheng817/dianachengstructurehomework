#ifndef TRILOGY_TREE_H
#define TRILOGY_TREE_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* 树。下标从 0 开始，输入合法，输出区容量充足，输入输出不重叠。
   未另行注明时，序列长度和树结点数最多 256。具体要求见各题。 */
typedef struct TreeNode {
    int value;
    struct TreeNode *left, *right;
} TreeNode;

/* 04 昆仑镜 · 镜纹解封。每个结点的 value 是一个符文编号，NULL 表示缺枝。
   判断整棵树左右是否互为镜像。分叉位置和符文值都要匹配，空树和单结点对称。
   不得修改或释放输入结点。要求 O(n) 时间。 */
bool is_symmetric(TreeNode *root);

/* 17 神农鼎 · 照方炼药。开放设计。以下是输入和输出格式，内部组织方式自定。 */
#define MAX_ITEMS 256
typedef struct { int product, material, quantity; } Recipe;
typedef struct { int id, quantity; } Item;
typedef struct {
    Item consume[MAX_ITEMS]; int consume_count;  /* 取自行囊 */
    Item missing[MAX_ITEMS]; int missing_count;  /* 仍缺的原料 */
    Item steps[MAX_ITEMS];   int step_count;     /* 每步新炼出的成品与份数 */
} CraftPlan;

/* 每条记录表示炼 1 份 product 需要 quantity 份 material。同成品的材料全部需要。
   两数组均无序且只读，记录数各为 0..256，长度为 0 时可传 NULL。编号 1..256，
   数量为正。每个成品有唯一配方，材料可共用；同一材料在同一配方中只列一次。
   行囊按编号合并。游戏保证无循环依赖，所需数量和中间计算可用 int 表示。
   新炼 quantity 份 target，已有目标不抵扣。其余物品优先取库存，不足才照方炼制。
   无配方的材料只能来自行囊。共用库存只能用一次。每张输出表内同编号合并，
   只写正数项及实际条数。无需清零未用槽。consume 和 missing 的顺序不限。
   1 可炼。missing_count=0，写出消耗及步骤。先备齐材料再合成，独立步骤顺序不限。
   0 缺料。只报全部缺口，consume_count 和 step_count 均为 0，不执行任何一步。
  -1 参数错误（空输出、数组缺失、计数或编号越界、非正数量、目标无配方）或分配失败。
  -2 尚未实现。各次调用独立。处理 R 条配方、I 条库存、V 个编号，时间上限
   O((R+I+V)^2)，额外空间 O(R+I+V)，不可按炼制份数逐份枚举。 */
int make_plan(const Recipe recipes[], int recipe_count,
              const Item inventory[], int item_count,
              int target, int quantity, CraftPlan *plan);

/* 17 · 批量炼制（必做）。配方和库存约定与 make_plan 相同。
   返回 0..limit 内最多能新炼的份数，0 表示一份也不够。limit 在 1..1000000000。
   参数错误返回 -1。输入只读，保证上限内的中间计算能用 int 表示。
   时间 O((R+I+V)^2 log(limit+1))，额外空间 O(R+I+V)。 */
int max_batch(const Recipe recipes[], int recipe_count,
              const Item inventory[], int item_count, int target, int limit);

/* 17 · 自动配药（选做）。一次只新炼一份目标。每行是一张独立药方，
   一炉产出一份 product，消耗 material 内每项各一份。末尾空位填 0。
   相同 product 的行可以任选其一。库存共用，药引有库存就优先使用。
   游戏保证输入合法，编号 1..256，药方 1..12 张，每种至多两张，
   各有 1..3 种不同材料，无环。即使从零库存展开，任一方案至多十炉。
   目标有配方且不会作为材料。库存可空。材料不足时可回头换方。
   可行时按实际开炉顺序将药方数组下标（从 0 开始）写入 out，返回炉数。
   同一药方可多次使用，不限正确方案。不可行返回 0。只读输入，不得留下多余产物。
   保留 -2 表示暂不挑战。设最多 D 炉，允许 O(2^D (R+I+V+D)) 时间。 */
enum { AUTO_STEPS=10, AUTO_RECIPES=12 };
typedef struct { int product, material[3]; } Formula;
int auto_plan(const Formula recipes[], int recipe_count,
              const Item inventory[], int item_count, int target, int out[AUTO_STEPS]);

#endif
