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

static int test_next_goals(void) {
    Goal t[]={{IN_ORDER,2,{1,2}},{TOGETHER,2,{3,4}},{TODO,0,{0}},{TODO,0,{0}},{TODO,0,{0}}};
    int out[5]={0};
    EXPECT(next_goals(t,0,out)==2 && out[0]==3 && out[1]==4);
    t[3].kind=DONE;
    EXPECT(next_goals(t,0,out)==1 && out[0]==4);
    t[4].kind=DONE;
    EXPECT(next_goals(t,0,out)==1 && out[0]==2);
    t[2].kind=DONE;
    EXPECT(next_goals(t,0,out)==0);
    return 1;
}

static int test_prerequisites(void) {
    int p[]={-1,0,0,1,3}, learned[]={1,0,0,0,0}, out[5]={0};
    EXPECT(prerequisites(p,learned,4,out)==2 && out[0]==1 && out[1]==3);
    EXPECT(prerequisites(p,learned,0,out)==0);
    learned[1]=1; EXPECT(prerequisites(p,learned,3,out)==0);
    return 1;
}

static int test_tree(void) {
    /* 双人战，敌方余 109，双方能撑过两轮，我方灵力充足。 */
    const Turn win={{-1,-1,-1},1},loss={{-1,-1,-1},0};
    const Turn t[]={{{1,2,3},0},{{4,5,6},0},{{7,8,9},0},{{10,11,12},0},
                    win,win,loss,win,win,win,loss,win,loss};
    int out[3]={0};
    EXPECT(victories(t,out)==6 && out[0]==2 && out[1]==3 && out[2]==1);
    const Turn short_tree[]={{{2,-1,1},0},{{-1,3,-1},0},win,win};
    EXPECT(victories(short_tree,out)==2 && out[0]==1 && out[1]==0 && out[2]==1);
    return 1;
}

static const Test cases[] = {
    {4, "is_symmetric", "mirror", test_symmetric},
    {11, "next_goals", "next_goals", test_next_goals},
    {26, "prerequisites", "prerequisites", test_prerequisites},
    {29, "victories", "tree", test_tree},
};

const Suite tree_suite = {"tree", cases, sizeof cases / sizeof cases[0]};
