#ifndef COURSE_CRAFT_DEMO_H
#define COURSE_CRAFT_DEMO_H
#include "tree.h"

/* 药方试炼的输入。与剧情背包隔离，反复试炼不消耗存档里的物品。
   1 祛邪丹  2 清心露  3 灵元散  4 仙灵草  5 百草液  6 月露
   7 灵芝  8 雪莲  9 甘草  10 青叶  11 冰晶 */
static const Recipe craft_formula[] = {
    {5,10,2},{1,3,1},{8,11,1},{2,6,1},{3,7,1},
    {1,2,1},{8,10,2},{5,9,3},{1,4,2},{3,8,1},{2,5,2}
};
static const Item craft_stock[][7] = {
    {{4,2},{5,1},{6,1},{7,1},{9,3},{10,4},{11,1}},
    {{4,2},{5,1},{6,1},{7,1},{9,1},{10,2},{11,1}},
    {{4,2},{2,1},{6,1},{7,1},{9,3},{10,4},{11,1}},
    {{4,2},{3,1},{6,1},{7,1},{9,6},{10,4},{11,1}}
};
enum {
    CRAFT_FORMULA_COUNT = sizeof craft_formula / sizeof *craft_formula,
    CRAFT_STOCK_COUNT = sizeof craft_stock[0] / sizeof *craft_stock[0],
    CRAFT_SCENES = sizeof craft_stock / sizeof *craft_stock
};

/* 批量炼制。已有一瓶百草液，青叶共十二片。 */
static const Item batch_stock[] = {{4,10},{5,1},{6,5},{7,5},{9,30},{10,12},{11,5}};
enum { BATCH_LIMIT = 5 };
/* 单独的换方小试。甲乙均制清心露，灵元散还需同一朵雪莲。 */
static const Formula alt_formula[] = {
    {2,{8,6}}, {2,{5,6}}, {3,{8,7}}, {1,{2,3}}
};
static const Item alt_stock[] = {{8,1},{6,1},{5,1},{7,1}};
#endif
