#include "linked_list.h"
#include "../test.h"
#include <stdlib.h>
#include <limits.h>

static int test_cover(void) {
    ChapterMenu menu={0};
    const int normal[]={0,1,2,3}, shuffled[]={2,0,3,1}, single[]={3};
    puts("\n  1/4 从起向左到结，再从结向右回到起");
    EXPECT(init_cover(&menu,normal,4)==0 && menu.current==&menu.nodes[0]);
    EXPECT(move_cover(&menu,LEFT)==3 && menu.current==&menu.nodes[3]);
    EXPECT(move_cover(&menu,RIGHT)==0 && menu.current==&menu.nodes[0]);
    EXPECT(move_cover(&menu,RIGHT)==1 && move_cover(&menu,RIGHT)==2);
    EXPECT(move_cover(&menu,RIGHT)==3 && move_cover(&menu,RIGHT)==0);

    /* 菜单顺序可以与结点编号不同。逐个检查两条链接。 */
    puts("  2/4 打乱顺序，检查每个结点的左右邻居");
    EXPECT(init_cover(&menu,shuffled,4)==2 && menu.current==&menu.nodes[2]);
    for(int i=0;i<4;i++){
        const Chapter *node=&menu.nodes[shuffled[i]];
        EXPECT(node->id==shuffled[i]);
        EXPECT(node->prev==&menu.nodes[shuffled[(i+3)%4]]);
        EXPECT(node->next==&menu.nodes[shuffled[(i+1)%4]]);
    }
    EXPECT(move_cover(&menu,RIGHT)==0 && menu.current==&menu.nodes[0]);
    EXPECT(move_cover(&menu,LEFT)==2 && move_cover(&menu,LEFT)==1);
    puts("  3/4 两项和三项重建，移动只改变 current");
    for(int n=2;n<=3;n++) {
        EXPECT(init_cover(&menu,shuffled,n)==2);
        for(int i=0;i<n;i++) {
            Chapter *node=&menu.nodes[shuffled[i]];
            EXPECT(menu.current==node && node->id==shuffled[i]);
            EXPECT(node->prev==&menu.nodes[shuffled[(i+n-1)%n]]);
            EXPECT(node->next==&menu.nodes[shuffled[(i+1)%n]]);
            EXPECT(move_cover(&menu,RIGHT)==shuffled[(i+1)%n]);
            EXPECT(menu.current==node->next);
        }
        EXPECT(move_cover(&menu,LEFT)==shuffled[n-1]);
    }
    puts("  4/4 单项自环与空菜单");
    EXPECT(init_cover(&menu,single,1)==3 && menu.current==&menu.nodes[3]);
    EXPECT(menu.nodes[3].prev==menu.current && menu.nodes[3].next==menu.current);
    EXPECT(move_cover(&menu,LEFT)==3 && move_cover(&menu,RIGHT)==3);
    EXPECT(init_cover(&menu,NULL,0)==-1 && menu.current==NULL);
    EXPECT(move_cover(&menu,LEFT)==-1 && move_cover(&menu,RIGHT)==-1);
    return 1;
}

static int test_bag_add(void) {
    BagNode head={0};
    puts("\n  1/5 空行囊，加入桃木剑 ×1");
    EXPECT(bag_add(&head,0,1)==1);
    BagNode *sword=head.next;
    EXPECT(sword && sword->itemId==0 && sword->quantity==1 && !sword->next);
    puts("  2/5 新物品尾插，保持原结点");
    EXPECT(bag_add(&head,4,1)==1 && head.next==sword);
    BagNode *med=sword->next;
    EXPECT(med && med->itemId==4 && med->quantity==1 && !med->next);
    EXPECT(bag_add(&head,3,1)==1 && head.next==sword && sword->next==med);
    BagNode *ring=med->next;
    EXPECT(ring && ring->itemId==3 && ring->quantity==1 && !ring->next);
    puts("  3/5 已有金创药 ×1，再加 2 份");
    EXPECT(bag_add(&head,4,2)==1);
    if (sword->next!=med || med->quantity!=3 || med->next!=ring || ring->next) {
        printf("  期望金创药 ×3 且只占一格，原结点实际为 ×%d。请检查重复插入。\n",med->quantity);
        return 0;
    }
    puts("  4/5 首尾重复、顺序与数量");
    EXPECT(bag_add(&head,0,1)==1 && bag_add(&head,3,5)==1);
    EXPECT(head.next==sword && sword->quantity==2 && sword->next==med);
    EXPECT(med->quantity==3 && med->next==ring && ring->quantity==6 && !ring->next);
    puts("  5/5 非法输入与数量溢出，不能改动原表");
    EXPECT(bag_add(&head,4,0)==0 && bag_add(&head,4,-2)==0);
    EXPECT(bag_add(&head,-1,1)==0 && bag_add(NULL,4,1)==0);
    EXPECT(bag_add(&head,4,INT_MAX)==0);
    EXPECT(head.next==sword && sword->next==med && med->next==ring && !ring->next);
    EXPECT(sword->quantity==2 && med->quantity==3 && ring->quantity==6);
    free(ring); free(med); free(sword);
    return 1;
}

/* 第 03 题自行构造行囊，不依赖第 02 题的实现。 */
static int test_bag_consume(void) {
    BagNode head = {0};
    puts("\n  1/5 空表、无效输入");
    EXPECT(bag_consume(NULL,4,1)==0 && bag_consume(&head,4,1)==0 && !head.next);
    BagNode *sword=malloc(sizeof *sword), *med=malloc(sizeof *med);
    BagNode *ring=malloc(sizeof *ring), *hat=malloc(sizeof *hat);
    EXPECT(sword && med && ring && hat);
    *hat=(BagNode){1,3,NULL};
    *ring=(BagNode){3,1,hat};
    *med=(BagNode){4,2,ring};
    *sword=(BagNode){0,1,med};
    head.next=sword;
    puts("  2/5 物品不存在、库存不足、参数不合法，保持原链");
    EXPECT(!bag_consume(&head,2,1) && !bag_consume(&head,4,3));
    EXPECT(!bag_consume(&head,4,0) && !bag_consume(&head,4,-1) && !bag_consume(&head,-1,1));
    EXPECT(head.next==sword && sword->next==med && med->quantity==2 && med->next==ring);
    EXPECT(ring->next==hat && hat->quantity==3 && !hat->next);
    puts("  3/5 两份金创药用掉一份，仍是同一结点");
    EXPECT(bag_consume(&head,4,1)==1);
    EXPECT(sword->next==med && med->itemId==4 && med->quantity==1 && med->next==ring);
    puts("  4/5 用完最后一份，前驱应接到原后继");
    EXPECT(bag_consume(&head,4,1)==1);
    EXPECT(head.next==sword && sword->next==ring && ring->itemId==3 && ring->next==hat);
    EXPECT(bag_consume(&head,4,1)==0 && sword->next==ring);
    puts("  5/5 批量消耗、删除尾结点、首结点和唯一结点");
    EXPECT(bag_consume(&head,1,2)==1 && ring->next==hat && hat->quantity==1);
    EXPECT(bag_consume(&head,1,1)==1 && !ring->next);
    EXPECT(bag_consume(&head,0,1)==1 && head.next==ring && ring->quantity==1);
    EXPECT(bag_consume(&head,3,1)==1 && !head.next && !bag_consume(&head,3,1));
    return 1;
}

/* 10 每组均通过公开接口存档。按指针身份检查整条链，再实际修改源物品。 */
static int same_state(const GameState *a, const GameState *b) {
    return a->scene==b->scene && a->stage==b->stage && a->dir==b->dir &&
           a->x==b->x && a->y==b->y && a->hp==b->hp &&
           a->mp==b->mp && a->seconds==b->seconds;
}

static int copied_items(const BagNode *p, const BagNode *src, int n) {
    for (int i=0; i<n; ++i) {
        if (!p) { puts("  存档缺少行囊结点，请检查头结点与尾插。"); return 0; }
        for (int j=0; j<n; ++j) if (p==src+j) {
            puts("  期望每个物品有独立副本。存档与当前行囊共用结点，请逐个复制。");
            return 0;
        }
        if (p->itemId!=src[i].itemId || p->quantity!=src[i].quantity) {
            puts("  存档物品的顺序、编号或数量不符。"); return 0;
        }
        p=p->next;
    }
    if (p) puts("  最后一个结点的 next 应为 NULL。");
    return p==NULL;
}

static void release_items(BagNode *p) {
    while (p) { BagNode *next=p->next; free(p); p=next; }
}

#ifdef CLASSROOM_SAVE_PROBE
SaveProbe classroom_save_probe;
#define SAVE_GROUPS "/7 "
#else
#define SAVE_GROUPS "/6 "
#endif
static int test_save_game(void) {
    SaveSlot slots[SAVE_COUNT]={0};
    SaveSlot *a=&slots[1], *b=&slots[4];
    GameState live={.scene=3,.stage=-4,.dir=-2,.hp=61,.mp=12,
                    .x=121.75,.y=402.5,.seconds=3902};
    GameState first=live;
    puts("\n  1" SAVE_GROUPS "空行囊也能保存人物位置、属性和剧情");
    EXPECT(save_game(a,&live)==1);
    EXPECT(a->used==1 && same_state(&a->state,&first) && !a->state.bag.next);
    EXPECT(same_state(&live,&first) && !live.bag.next);
    puts("  2" SAVE_GROUPS "三件物品按原顺序复制，不能共用结点");
    BagNode items[3]={{0,1,NULL},{4,3,NULL},{2,1,NULL}};
    items[0].next=items+1; items[1].next=items+2;
    live.bag.next=items;
    EXPECT(save_game(a,&live)==1 && a->used==1);
    EXPECT(live.bag.next==items && items[0].next==items+1 && items[1].next==items+2 &&
           !items[2].next && items[0].itemId==0 && items[0].quantity==1 &&
           items[1].itemId==4 && items[1].quantity==3 && items[2].itemId==2 && items[2].quantity==1);
    EXPECT(copied_items(a->state.bag.next,items,3));
    puts("  3" SAVE_GROUPS "用药、移动、切换场景，两个存档互相独立");
    items[1].quantity=1; live.hp=100; live.mp=35; live.x=810.125;
    live.scene=12; live.stage=10; live.dir=1; live.seconds+=137;
    GameState second=live;
    EXPECT(save_game(b,&live)==1 && b->used==1);
    EXPECT(same_state(&live,&second) && same_state(&b->state,&second));
    EXPECT(copied_items(b->state.bag.next,items,3));
    EXPECT(same_state(&a->state,&first) && a->state.bag.next->next->quantity==3);
    for (BagNode *p=a->state.bag.next;p;p=p->next)
        for (BagNode *q=b->state.bag.next;q;q=q->next) EXPECT(p!=q);
    puts("  4" SAVE_GROUPS "用单件物品覆盖旧档，再用空行囊覆盖");
    live.bag.next=&items[2]; live.seconds=0;
    EXPECT(save_game(a,&live)==1 && a->used==1 && same_state(&a->state,&live));
    EXPECT(copied_items(a->state.bag.next,items+2,1));
    live.bag.next=NULL;
    EXPECT(save_game(a,&live)==1 && a->used==1 && !a->state.bag.next);
    EXPECT(copied_items(b->state.bag.next,items,3));
    puts("  5" SAVE_GROUPS "空参数不破坏已有进度");
    BagNode *old=b->state.bag.next;
    EXPECT(save_game(NULL,&live)==0 && save_game(b,NULL)==0);
    EXPECT(b->used==1 && b->state.bag.next==old && same_state(&b->state,&second));
    EXPECT(copied_items(old,items,3));
    puts("  6" SAVE_GROUPS "反复覆盖长链，其他槽位保持不变");
    BagNode many[256];
    for (int i=0;i<256;++i) many[i]=(BagNode){511-i,INT_MAX-i,i==255?NULL:many+i+1};
    live.bag.next=many;
    for (int j=0;j<4;++j) {
        live.hp=87-j; live.seconds+=99;
        EXPECT(save_game(a,&live)==1 && same_state(&a->state,&live));
        EXPECT(copied_items(a->state.bag.next,many,256));
    }
    EXPECT(!slots[0].used && !slots[2].used && !slots[3].used);
    EXPECT(copied_items(b->state.bag.next,items,3));
    release_items(a->state.bag.next);
    release_items(b->state.bag.next);
#ifdef CLASSROOM_SAVE_PROBE
    puts("  7" SAVE_GROUPS "覆盖中途内存不足，释放临时链并保留旧档");
    SaveSlot original={0};
    classroom_save_probe=(SaveProbe){1,-1,0};
    EXPECT(save_game(&original,&second)==1);
    EXPECT(classroom_save_probe.live==3);
    BagNode *before=original.state.bag.next;
    for (int i=0;i<3;++i) {
        classroom_save_probe.remaining=i;
        if (save_game(&original,&live)!=0 || classroom_save_probe.live!=3) {
            puts("  期望分配失败时返回 0，释放新分配的结点，并保留原存档。");
            return 0;
        }
        EXPECT(original.used==1 && original.state.bag.next==before);
        EXPECT(same_state(&original.state,&second) && copied_items(before,items,3));
    }
    classroom_save_probe.remaining=-1;
    EXPECT(save_game(&original,&live)==1 && copied_items(original.state.bag.next,many,256));
    release_items(original.state.bag.next);
    if (classroom_save_probe.live!=0) {
        puts("  期望覆盖成功后释放旧存档的每个数据结点。"); return 0;
    }
    classroom_save_probe.active=0;
#endif
    return 1;
}

/* 按指定下标建链，先独立记录期望次序，避免被修改后的 next 影响验收。 */
static int expect_cues(const int *a,int na,const int *s,int ns) {
    Cue pool[256], before[256];
    int ids[256], expected[256], n=na+ns;
    for (int i=0;i<256;i++) {
        ids[i]=(73*i+17)%256;
        pool[i]=(Cue){-47,-1};
    }
    for (int i=0;i<n;i++) {
        int next=(i+1==na || i+1==n) ? -1 : ids[i+1];
        pool[ids[i]]=(Cue){i<na?a[i]:s[i-na],next};
    }
    for (int i=0;i<256;i++) before[i]=pool[i];
    for (int i=0;i<n;i++) {
        int rank=0;
        for (int j=0;j<n;j++) {
            int x=pool[ids[j]].tick, y=pool[ids[i]].tick;
            if (x<y || (x==y && j<i)) rank++;
        }
        expected[rank]=ids[i];
    }
    int p=merge_cues(pool,na?ids[0]:-1,ns?ids[na]:-1);
    for (int i=0;i<n;i++) {
        if (p!=expected[i]) {
            printf("  期望第 %d 个事件是结点 %d，实际为 %d。检查新头、同刻优先级和后继。\n",i+1,expected[i],p);
            return 0;
        }
        p=pool[p].next;
    }
    if (p!=-1) {puts("  期望末尾为 -1，请检查是否成环或重复接入。");return 0;}
    for (int i=0;i<256;i++) {
        if (pool[i].tick!=before[i].tick || (before[i].tick==-47 && pool[i].next!=before[i].next)) {
            puts("  期望只改原有两条链的 next，保留时间与无关结点。");return 0;
        }
    }
    return 1;
}

static int test_merge_cues(void) {
    const int a[]={0,479,880,1280,1550,1710,2150}, s[]={0,930,1520,1870};
    puts("\n  1/8 两条空链，返回 -1");
    EXPECT(expect_cues(NULL,0,NULL,0));
    puts("  2/8 一条链为空，保留另一整条链");
    EXPECT(expect_cues(a,7,NULL,0) && expect_cues(NULL,0,s,4));
    puts("  3/8 同刻先出手再发声，下标 0 也能作结点");
    Cue q[]={{930,-1},{0,3},{0,0},{880,-1}};
    EXPECT(merge_cues(q,2,1)==2 && q[2].next==1 && q[1].next==3 && q[3].next==0 && q[0].next==-1);
    puts("  4/8 音效先到，不能固定动作链为新头");
    EXPECT(expect_cues((int[]){3,5},2,(int[]){1,2,4,6},4));
    puts("  5/8 多个同刻动作与音效，保留两条链内部的先后");
    EXPECT(expect_cues((int[]){4,4,4,7},4,(int[]){4,4,7},3));
    puts("  6/8 任意一条链先结束，余下整段不能丢");
    EXPECT(expect_cues(a,1,s+1,3) && expect_cues(a+1,6,s,1));
    puts("  7/8 隋营合击的完整声画时间线");
    EXPECT(expect_cues(a,7,s,4));
    puts("  8/8 256 个分散结点，检查端点、环和原始时间");
    int seq[128];
    for (int i=0;i<128;i++) seq[i]=i/3;
    EXPECT(expect_cues(seq,128,seq,128));
    return 1;
}

static const Test cases[] = {
    {1, "init_cover", "move_cover", test_cover},
    {2, "bag_add", "chest", test_bag_add},
    {3, "bag_consume", "consume", test_bag_consume},
    {10, "save_game", "save_game", test_save_game},
    {14, "merge_cues", "merge_cues", test_merge_cues},
};

const Suite linked_list_suite = {"linked_list", cases, sizeof cases / sizeof cases[0]};
