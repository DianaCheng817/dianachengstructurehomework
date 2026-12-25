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

static int test_merge_cues(void) {
    Cue q[]={{4,-1},{2,3},{1,0},{4,-1}};
    EXPECT(merge_cues(q,2,1)==2 && q[2].next==1 && q[1].next==0 && q[0].next==3 && q[3].next==-1);
    EXPECT(merge_cues(q,-1,2)==2 && merge_cues(q,-1,-1)==-1);
    return 1;
}

static int test_ring(void) {
    Ring r={{4,0,1,2,3},{1,2,3,4,0},0,5,{0},0};
    EXPECT(choose(&r,LEFT)==4);
    EXPECT(choose(&r,EXCLUDE)==0 && r.next[3]==0 && r.prev[0]==3);
    EXPECT(choose(&r,EXCLUDE)==1 && r.count==3);
    EXPECT(choose(&r,LEFT)==3);
    EXPECT(choose(&r,RESTORE)==0 && r.prev[0]==3 && r.next[0]==1);
    EXPECT(choose(&r,RESTORE)==4 && r.next[3]==4 && r.prev[0]==4);
    EXPECT(choose(&r,RIGHT)==0 && r.count==5);
    return 1;
}

static int test_common_page(void) {
    Page p[]={{7,-1},{9,0},{4,1},{4,1},{7,2},{7,-1},{9,5}};
    EXPECT(common_page(p,4,3)==1 && common_page(p,3,4)==1);
    EXPECT(common_page(p,4,2)==2 && common_page(p,3,3)==3);
    EXPECT(common_page(p,4,6)==-1 && common_page(p,-1,2)==-1);
    return 1;
}

static const Test cases[] = {
    {1, "init_cover", "move_cover", test_cover},
    {2, "bag_add", "chest", test_bag_add},
    {3, "bag_consume", "consume", test_bag_consume},
    {9, "merge_cues", "merge_cues", test_merge_cues},
    {12, "choose", "ring", test_ring},
    {31, "common_page", "common_page", test_common_page},
};

const Suite linked_list_suite = {"linked_list", cases, sizeof cases / sizeof cases[0]};
