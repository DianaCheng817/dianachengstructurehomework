#include "tree.h"
#include "../test.h"

static int check_mirror(TreeNode *nodes, int n, bool expected) {
    TreeNode before[256];
    for (int i=0;i<n;i++) before[i]=nodes[i];
    EXPECT(is_symmetric(nodes)==expected);
    for (int i=0;i<n;i++) {
        EXPECT(nodes[i].value==before[i].value);
        EXPECT(nodes[i].left==before[i].left && nodes[i].right==before[i].right);
    }
    return 1;
}

static int test_symmetric(void) {
    puts("\n  1/6 空树和单结点");
    TreeNode t[256]={{0}};
    EXPECT(is_symmetric(NULL) && check_mirror(t,1,true));
    puts("  2/6 只有一侧有分支");
    t[0].left=&t[2];
    EXPECT(check_mirror(t,3,false));
    puts("  3/6 外侧和内侧分别相配，结点存储顺序已打乱");
    t[0].right=&t[1];
    t[2]=(TreeNode){1,&t[6],&t[4]};
    t[1]=(TreeNode){1,&t[3],&t[5]};
    t[6].value=t[5].value=2;
    t[4].value=t[3].value=3;
    EXPECT(check_mirror(t,7,true));
    puts("  4/6 结构相同，但深层符文不同");
    t[6].left=&t[7]; t[5].right=&t[8];
    t[7].value=4; t[8].value=5;
    EXPECT(check_mirror(t,9,false));
    t[8].value=4;
    EXPECT(check_mirror(t,9,true));
    puts("  5/6 相同符文都在左边，缺枝位置不对称");
    t[5].left=&t[8]; t[5].right=NULL;
    EXPECT(check_mirror(t,9,false));
    puts("  6/6 深层同值树，内侧有一处缺枝");
    TreeNode deep[255]={{0}};
    for(int i=0;i<127;i++) {
        deep[i].left=&deep[2*i+1];deep[i].right=&deep[2*i+2];
    }
    EXPECT(check_mirror(deep,255,true));
    deep[100].right=NULL;
    EXPECT(check_mirror(deep,255,false));
    return 1;
}

#include "craft_demo.h"
#include <string.h>

/* 比较总量，单独验证依赖的先后关系，不要求与某份答案顺序一致。 */
static int same_items(const Item *items, int count, const Item *want, int n, const char *label) {
    if (count != n) {
        printf("期望 %s 有 %d 项，实际 %d 项。\n", label, n, count);
        return 0;
    }
    for (int i = 0; i < n; ++i) {
        int j = 0;
        while (j < count && items[j].id != want[i].id) ++j;
        if (j == count || items[j].quantity != want[i].quantity) {
            printf("期望 %s 中编号 %d 共 %d 份，请合并同编号记录。\n",label,want[i].id,want[i].quantity);
            return 0;
        }
    }
    return 1;
}

static int check_plan_case(const Recipe *r, int nr, const Item *bag, int nb, int target, int q,
                           const Item *used, int nu, const Item *steps, int ns, const Item *missing, int nm) {
    Recipe in[MAX_ITEMS];
    Item stock[MAX_ITEMS];
    CraftPlan plan;
    memset(&plan, 0xff, sizeof plan);
    memcpy(in, r, nr*sizeof *r);
    if (nb) memcpy(stock,bag,nb*sizeof *bag);
    int result=make_plan(in,nr,nb?stock:NULL,nb,target,q,&plan);
    if (result!=(nm==0)) {
        printf("期望返回 %d，实际返回 %d。%s\n",nm==0,result,result==-2?"请先实现 make_plan。":"");
        return 0;
    }
    EXPECT(!memcmp(r,in,nr*sizeof *r) && (!nb || !memcmp(bag,stock,nb*sizeof *bag)));
    EXPECT(same_items(plan.consume,plan.consume_count,used,nu,"consume"));
    EXPECT(same_items(plan.missing,plan.missing_count,missing,nm,"missing"));
    EXPECT(same_items(plan.steps,plan.step_count,steps,ns,"steps"));
    /* 逐炉验算实际余量。同一药引有少量库存时，也允许先开够用的那一炉。 */
    int available[MAX_ITEMS + 1] = {0};
    for(int i=0;i<nu;i++) available[used[i].id]=used[i].quantity;
    for(int i=0;i<ns;i++) {
        Item batch=plan.steps[i];
        for(int e=0;e<nr;e++) if(r[e].product==batch.id) {
            int m=r[e].material;
            available[m]-=r[e].quantity*batch.quantity;
            if(available[m]<0) {
                printf("第 %d 炉炼制 %d 前，材料 %d 还差 %d 份。\n",i+1,batch.id,m,-available[m]);
                return 0;
            }
        }
        available[batch.id]+=batch.quantity;
    }
    return 1;
}
#define PLAN_DEMO(k) craft_formula,CRAFT_FORMULA_COUNT,craft_stock[k],CRAFT_STOCK_COUNT,1,1
/* 独立校验进阶题，逐步扣料，不能把同一份库存给两炉。 */
static int check_auto(const Formula *r, int nr, const Item *bag, int nb, int target, int feasible) {
    Formula formulas[AUTO_RECIPES];
    Item inventory[MAX_ITEMS];
    int out[AUTO_STEPS], stock[MAX_ITEMS+1]={0}, produced[MAX_ITEMS+1]={0};
    memcpy(formulas,r,nr*sizeof *r);
    if(nb) memcpy(inventory,bag,nb*sizeof *bag);
    for(int i=0;i<AUTO_STEPS;++i) out[i]=-1;
    int n=auto_plan(formulas,nr,nb?inventory:NULL,nb,target,out);
    if(n==-2){ puts("期望完成自动配药。暂未挑战，不影响必做。");return 0; }
    EXPECT(!memcmp(r,formulas,nr*sizeof *r) && (!nb || !memcmp(bag,inventory,nb*sizeof *bag)));
    if(!feasible) return n==0;
    EXPECT(n>0 && n<=AUTO_STEPS);
    for(int i=0;i<nb;++i) stock[bag[i].id]+=bag[i].quantity;
    stock[target]=0;
    for(int i=0;i<n;++i) {
        EXPECT(out[i]>=0 && out[i]<nr);
        Formula f=r[out[i]];
        EXPECT(f.product!=target || i==n-1);
        ++produced[f.product];
        for(int j=0;j<3 && f.material[j];++j){
            int id=f.material[j];
            if(stock[id]<=0){
                printf("期望第 %d 炉开火前有材料 %d，检查是否重复取用。\n",i+1,id);
                return 0;
            }
            --stock[id];
        }
        ++stock[f.product];
    }
    EXPECT(stock[target]==1);
    for(int id=1;id<=MAX_ITEMS;++id)
        if(id!=target && produced[id]) EXPECT(stock[id]==0);
    /* 逆推最后一炉实际需要的材料，排除无关步骤。 */
    int need[MAX_ITEMS+1]={0};
    need[target]=1;
    for(int i=n-1;i>=0;--i){
        Formula f=r[out[i]];
        EXPECT(need[f.product]>0);
        --need[f.product];
        for(int j=0;j<3 && f.material[j];++j) ++need[f.material[j]];
    }
    return 1;
}

static int test_alternatives(void) {
    puts("\n  1/5 雪莲只有一朵，先试的方子可用，但会占掉另一炉的材料");
    EXPECT(check_auto(alt_formula,4,alt_stock,4,1,1));
    Formula onlyA[]={alt_formula[0],alt_formula[2],alt_formula[3]};
    EXPECT(check_auto(onlyA,3,alt_stock,4,2,1));
    EXPECT(check_auto(onlyA,3,alt_stock,4,1,0));
    puts("  2/5 无可行方案，必须归还所有试用药材");
    EXPECT(check_auto(alt_formula,4,alt_stock,2,1,0));
    EXPECT(check_auto(alt_formula,4,NULL,0,1,0));
    puts("  3/5 交换配方次序，允许不同的合法顺序和不同用料");
    Formula swapped[]={alt_formula[3],alt_formula[1],alt_formula[0],alt_formula[2]};
    EXPECT(check_auto(swapped,4,alt_stock,4,1,1));
    EXPECT(check_auto(swapped,4,(Item[]){{8,2},{7,1},{6,1},{5,1}},4,1,1));
    puts("  4/5 备好部分药引，已有成丹仍须新炼");
    EXPECT(check_auto(swapped,4,(Item[]){{2,1},{3,1},{1,2}},3,1,1));
    puts("  5/5 多层分支，跨层撤销，共用药引要分别配制");
    Formula deep[]={{6,{3,2}},{3,{4,8}},{4,{9}},{4,{10}},{2,{4,9}}};
    EXPECT(check_auto(deep,5,(Item[]){{9,1},{10,2},{8,1}},3,6,1));
    EXPECT(check_auto(deep,5,(Item[]){{9,1},{10,1},{8,1}},3,6,0));
    return 1;
}

#define PLAN_BATCH craft_formula,CRAFT_FORMULA_COUNT,batch_stock,CRAFT_STOCK_COUNT,1
static int test_craft(void) {
    extern int test_optional;
    if(test_optional) return test_alternatives();
    puts("\n  1/14 一步炼成，目标须新炼，库存有余量");
    Recipe one[]={{1,2,3}};
    Item bag[]={{1,8},{2,10}};
    EXPECT(check_plan_case(one,1,bag,2,1,2,(Item[]){{2,6}},1,(Item[]){{1,2}},1,NULL,0));
    puts("  2/14 空行囊，批量缺料，不得开炉");
    EXPECT(check_plan_case(one,1,NULL,0,1,3,NULL,0,NULL,0,(Item[]){{2,9}},1));
    puts("  3/14 乱序配方，半成品抵扣，共用青叶");
    EXPECT(check_plan_case(PLAN_DEMO(0),craft_stock[0],7,(Item[]){{5,1},{2,1},{8,1},{3,1},{1,1}},5,NULL,0));
    puts("  4/14 同时报出甘草、青叶的缺口");
    EXPECT(check_plan_case(PLAN_DEMO(1),NULL,0,NULL,0,(Item[]){{9,2},{10,2}},2));
    puts("  5/14 已有清心露，不再消耗月露、甘草");
    EXPECT(check_plan_case(PLAN_DEMO(2),(Item[]){{2,1},{4,2},{7,1},{10,2},{11,1}},5,
        (Item[]){{8,1},{3,1},{1,1}},3,NULL,0));
    puts("  6/14 已有灵元散，每份百草液分别需要三份甘草");
    EXPECT(check_plan_case(PLAN_DEMO(3),(Item[]){{3,1},{4,2},{6,1},{9,6},{10,4}},5,
        (Item[]){{5,2},{2,1},{1,1}},3,NULL,0));
    puts("  7/14 共用半成品只能取一次，无关配方要跳过");
    Recipe shared[]={{4,9,3},{2,4,1},{256,3,1},{12,43,1},{3,4,2},{256,2,1}};
    EXPECT(check_plan_case(shared,6,(Item[]){{9,15},{4,1}},2,256,2,(Item[]){{4,1},{9,15}},2,
        (Item[]){{4,5},{2,2},{3,2},{256,2}},4,NULL,0));
    puts("  8/14 深层配方，大批量与编号上界");
    Recipe chain[255]; Item order[255];
    for (int i=0;i<255;++i) {chain[i]=(Recipe){i+1,i+2,1}; order[i]=(Item){i+1,10000000};}
    Item end={256,10000000};
    EXPECT(check_plan_case(chain,255,&end,1,1,end.quantity,&end,1,order,255,NULL,0));
    puts("  9/14 空指针、数量、长度、目标与编号检查");
    CraftPlan p;
    EXPECT(make_plan(NULL,1,NULL,0,1,1,&p)==-1);
    EXPECT(make_plan(one,1,NULL,1,1,1,&p)==-1);
    EXPECT(make_plan(one,1,bag,2,1,1,NULL)==-1);
    EXPECT(make_plan(one,1,bag,2,2,1,&p)==-1);
    EXPECT(make_plan(one,1,bag,2,1,0,&p)==-1);
    EXPECT(make_plan(one,1,bag,-1,1,1,&p)==-1);
    EXPECT(make_plan((Recipe[]){{1,257,1}},1,NULL,0,1,1,&p)==-1);
    EXPECT(make_plan(one,1,(Item[]){{0,1}},1,1,1,&p)==-1);
    puts("  10/14 重复调用，变更记录顺序，跨批共用原料");
    for (int i=1;i<=64;++i) {
        Recipe r[]={{3,5,2},{1,2,2},{2,5,i},{1,3,3}};
        Recipe t=r[0]; r[0]=r[i%4]; r[i%4]=t;
        Item stock[]={{5,2*i*i+6*i}};
        EXPECT(check_plan_case(r,4,stock,1,1,i,stock,1,(Item[]){{2,2*i},{3,3*i},{1,i}},3,NULL,0));
    }
    puts("  11/14 批量炼制，已有一份百草液，两颗够用，三颗不足");
    int n=max_batch(PLAN_BATCH, BATCH_LIMIT);
    if (n!=2) {
        printf("期望最多炼 2 颗，实际 %d。%s\n",n,n==-2?"请实现 max_batch。":"");
        return 0;
    }
    EXPECT(max_batch(PLAN_BATCH,1)==1);
    puts("  12/14 空行囊、恰到上限、目标成品不抵扣");
    EXPECT(max_batch(one,1,NULL,0,1,10)==0);
    EXPECT(max_batch(one,1,bag,2,1,3)==3);
    EXPECT(max_batch(one,1,bag,2,1,10)==3);
    puts("  13/14 大批量与共享药引，不能从一份起逐个尝试");
    Recipe big[]={{1,2,1},{2,3,1}};
    Item lots[]={{2,4567},{3,950000000}};
    EXPECT(max_batch(big,2,lots,2,1,1000000000)==950004567);
    EXPECT(max_batch(shared,6,(Item[]){{9,15},{4,1}},2,256,100)==2);
    EXPECT(lots[0].quantity==4567 && lots[1].quantity==950000000);
    puts("  14/14 批量参数检查与重复调用");
    EXPECT(max_batch(one,1,bag,2,1,0)==-1);
    EXPECT(max_batch(one,1,bag,2,1,1000000001)==-1);
    EXPECT(max_batch(NULL,1,bag,2,1,4)==-1);
    EXPECT(max_batch(one,1,bag,2,2,4)==-1);
    for(int i=1;i<=64;++i) {
        Item b[]={{2,3*i+2}};
        EXPECT(max_batch(one,1,b,1,1,99)==i && b[0].quantity==3*i+2);
    }
    return 1;
}
#undef PLAN_DEMO
#undef PLAN_BATCH

static const Test cases[] = {
    {17, "make_plan", "craft", test_craft},
    {4, "is_symmetric", "mirror", test_symmetric},
};

const Suite tree_suite = {"tree", cases, sizeof cases / sizeof cases[0]};
