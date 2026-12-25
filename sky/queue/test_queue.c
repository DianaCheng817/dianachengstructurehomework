#include "queue.h"
#include "../test.h"
#include <math.h>

static int test_footprints(void) {
    TrailQueue q={0};
    Position p={-1,-2};
    puts("\n  1/5 空队不改输出");
    EXPECT(dequeue(&q,&p)==0 && p.x==-1 && p.y==-2);
    EXPECT(!q.front && !q.rear && !q.size);
    puts("  2/5 走过同一位置也要保留两次足迹");
    for(int i=0;i<2;i++) EXPECT(enqueue(&q,(Position){273,565})==1);
    EXPECT(q.size==2 && q.rear==2 && q.front==0);
    EXPECT(dequeue(&q,&p)==1 && p.x==273 && p.y==565);
    EXPECT(dequeue(&q,&p)==1 && p.x==273 && p.y==565);
    EXPECT(q.front==2 && q.rear==2 && q.size==0);
    puts("  3/5 跨过数组末尾，64 格均可用");
    for(int i=0;i<CAPACITY;i++) {
        EXPECT(enqueue(&q,(Position){i,600-i})==1);
        EXPECT(q.front==2 && q.rear==(3+i)%CAPACITY && q.size==i+1);
    }
    puts("  4/5 满队拒绝覆盖，随后按原顺序取出");
    EXPECT(enqueue(&q,(Position){55,77})==0);
    EXPECT(q.size==CAPACITY && q.front==2 && q.rear==2);
    for(int i=0;i<CAPACITY;i++) {
        EXPECT(dequeue(&q,&p)==1 && p.x==i && p.y==600-i);
        EXPECT(q.front==(3+i)%CAPACITY && q.rear==2 && q.size==CAPACITY-1-i);
    }
    puts("  5/5 边走边取，反复回绕");
    for(int i=0;i<300;i++){
        EXPECT(enqueue(&q,(Position){i,8+i})==1);
        if(i>=5) EXPECT(dequeue(&q,&p)==1 && p.x==i-5 && p.y==i+3);
    }
    EXPECT(q.size==5 && q.front==297%CAPACITY && q.rear==302%CAPACITY);
    return 1;
}

static int test_save_trail(void) {
    Trail q={.head=62,.size=4};
    q.p[62].x=1; q.p[63].x=2; q.p[0].x=3; q.p[1].y=4;
    Point out[64]={0};
    EXPECT(save_trail(&q,out)==4 && out[0].x==1 && out[1].x==2 && out[2].x==3 && out[3].y==4);
    q.size=0; EXPECT(save_trail(&q,out)==0);
    return 1;
}

static int test_trail(void) {
    Trail q={.head=62,.size=3,.length=80};
    q.p[62]=(Point){0,0}; q.p[63]=(Point){40,0}; q.p[0]=(Point){40,40};
    Point out[TRAIL_CAP]={0};
    EXPECT(follow(&q,(Point){40,40},65,out)==0 && q.size==3);
    EXPECT(follow(&q,(Point){105,40},65,out)==2);
    EXPECT(out[0].x==40 && out[0].y==0 && out[1].x==40 && out[1].y==40);
    EXPECT(q.head==0 && q.size==2 && fabs(q.length-65)<1e-6);
    return 1;
}

static int test_next_actor(void) {
    ActionQueue q={.actor={[7]=1,[0]=2,[1]=3},.head=7,.size=3};
    EXPECT(next_actor(&q,50)==1 && q.head==0 && q.size==2);
    EXPECT(next_actor(&q,5)==2 && q.head==1 && q.size==1);
    EXPECT(next_actor(&q,0)==-1 && q.size==0);
    EXPECT(next_actor(&q,100)==-1);
    ActionQueue solo={.actor={1,3},.size=2};
    EXPECT(next_actor(&solo,200)==1 && next_actor(&solo,155)==3 && solo.size==0);
    return 1;
}

static int test_pop_due(void) {
    EventHeap h={.data={{280,9},{810,2},{510,7},{900,0},{810,6},{810,1}},.size=6};
    EXPECT(pop_due(&h,250)==-1 && h.size==6 && h.data[0].tick==280);
    EXPECT(pop_due(&h,850)==9 && h.size==5 && h.data[0].seq==7);
    EXPECT(pop_due(&h,850)==7 && h.data[0].seq==1);
    EXPECT(pop_due(&h,850)==1 && pop_due(&h,850)==2 && pop_due(&h,850)==6);
    EXPECT(pop_due(&h,850)==-1 && h.size==1);
    EXPECT(pop_due(&h,900)==0 && h.size==0 && pop_due(&h,999)==-1);
    return 1;
}

static const Test cases[] = {
    {5, "enqueue", "dequeue", test_footprints},
    {24, "save_trail", "save_trail", test_save_trail},
    {25, "follow", "trail", test_trail},
    {27, "next_actor", "next_actor", test_next_actor},
    {28, "pop_due", "pop_due", test_pop_due},
};

const Suite queue_suite = {"queue", cases, sizeof cases / sizeof cases[0]};
