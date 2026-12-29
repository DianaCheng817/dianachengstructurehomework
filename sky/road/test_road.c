#include "../test.h"
#include "road.h"
#include <string.h>

extern int test_optional;
static Event a[ROAD_MAX];
static int ids[CLIPS + 1];
static Summary s;
static Practice tasks[TASKS];

static void make(int n) {
    for (int i=0;i<n;i++) a[i]=(Event){i,1,5,7,2,10,9,i+1<n?a+i+1:NULL};
    memset(&s,0,sizeof s);
    for (int i=0;i<=CLIPS;i++) ids[i]=-1;
}

static int bonus(void) {
    puts("\n  1/5 空片单和零预算");
    make(3);
    EXPECT(road_cut(a,0,0,ids)==0);
    EXPECT(road_cut(a,1,0,ids)==-1);
    puts("  2/5 每章都要出现，预算不足");
    a[2].chapter=6;
    EXPECT(road_cut(a,3,17,ids)==-1);
    puts("  3/5 不能只挑分数最高的一句");
    a[2].chapter=1;
    a[0].seconds=12; a[0].weight=15;
    a[1].id=12; a[2].id=23;
    EXPECT(road_cut(a,3,18,ids)==2 && ids[0]==12 && ids[1]==23);
    puts("  4/5 兼顾低权重章节和时间上限");
    make(12);
    a[11].chapter=5; a[11].weight=1;
    EXPECT(road_cut(a,12,90,ids)==10 && ids[9]==11);
    for (int i=0;i<9;i++) EXPECT(ids[i]>=0 && ids[i]<ids[i+1]);
    puts("  5/5 不重复取用，同分方案都可接受");
    make(4);
    a[0].weight=100; a[2].chapter=a[3].chapter=2;
    EXPECT(road_cut(a,4,18,ids)==2 && ids[0]==0 && (ids[1]==2 || ids[1]==3));
    EXPECT(road_cut(a,4,90,ids)==4);
    for(int i=0;i<4;i++) EXPECT(ids[i]==i);
    return 1;
}

static int test_road(void) {
    if (test_optional) return bonus();
    puts("\n  1/12 空行记与单结点");
    make(1);
    EXPECT(road_reverse(NULL)==NULL && road_reverse(a)==a && !a[0].next);
    road_summary(NULL,&s);
    EXPECT(!s.size && road_pick(NULL,ids)==0);
    puts("  2/12 原地反转，编号和结点地址不变");
    make(4);
    for(int i=0;i<4;i++) a[i].next=i?a+i-1:NULL;
    Event *p=road_reverse(a+3);
    for(int i=0;i<4;i++) {
        EXPECT(p==a+i && p->id==i && p->weight==10);
        p=p->next;
    }
    EXPECT(!p);
    puts("  3/12 连续停留和再次到访");
    make(6);
    a[2].place=255; a[3].place=0;
    a[1].stay=0; a[5].stay=11;
    road_summary(a,&s);
    EXPECT(s.size==3 && s.order[0]==5 && s.order[1]==255 && s.order[2]==0);
    EXPECT(s.visits[5]==2 && s.time[5]==15 && s.visits[255]==1 && s.time[0]==2);
    puts("  4/12 旧档时间未知，不能当作零");
    make(4);
    a[1].stay=-1; a[2].place=9;
    road_summary(a,&s);
    EXPECT(s.time[5]==-1 && s.time[9]==2);
    puts("  5/12 首末句、零号人物和到达记录");
    make(5);
    a[0].actor=a[3].actor=0; a[1].actor=-1; a[1].weight=a[1].seconds=0; a[4].actor=127;
    road_summary(a,&s);
    EXPECT(s.count[0]==2 && s.first[0]==0 && s.last[0]==3);
    EXPECT(s.count[7]==1 && s.first[7]==2 && s.last[7]==2);
    EXPECT(s.count[127]==1 && s.first[127]==4 && !s.count[2]);
    puts("  6/12 没有对白的地点不能入选片单");
    make(2);
    a[0].actor=a[1].actor=-1;
    a[0].seconds=a[0].weight=a[1].seconds=a[1].weight=0;
    EXPECT(road_pick(a,ids)==0);
    a[1].actor=0; a[1].seconds=a[1].weight=1;
    EXPECT(road_pick(a,ids)==1 && ids[0]==1);
    puts("  7/12 同权取早，最多十二句");
    make(16);
    EXPECT(road_pick(a,ids)==12 && ids[12]==-1);
    for(int i=0;i<12;i++) EXPECT(ids[i]==i);
    puts("  8/12 保留弱势章节，再按权重补足，最后按时间播放");
    make(16);
    a[15].chapter=a[14].chapter=6;
    a[14].weight=1; a[15].weight=2; a[13].weight=20;
    EXPECT(road_pick(a,ids)==12 && ids[10]==13 && ids[11]==15);
    for(int i=0;i<10;i++) EXPECT(ids[i]==i);
    puts("  9/12 六章满表，原记录可以重用");
    make(ROAD_MAX);
    for(int i=0;i<6;i++) {
        a[ROAD_MAX-6+i].chapter=i+1;
        a[ROAD_MAX-6+i].weight=90;
    }
    EXPECT(road_pick(a,ids)==12);
    for(int i=0;i<6;i++) EXPECT(ids[i]==i && ids[6+i]==ROAD_MAX-6+i);
    road_summary(a,&s);
    EXPECT(s.count[7]==ROAD_MAX && s.time[5]==2*ROAD_MAX);
    puts("  10/12 没有编译记录不推算次数");
    Study r={0};
    tasks[0].passed=1;
    road_study(tasks,&r);
    EXPECT(r.passed==1 && !r.runs && !r.once && !r.most);
    puts("  11/12 首次通过与后来修改分开统计");
    tasks[0]=(Practice){1,3,1};
    tasks[8]=(Practice){0,2,0};
    tasks[17]=(Practice){1,5,4};
    r=(Study){0};
    road_study(tasks,&r);
    EXPECT(r.passed==2 && r.runs==10 && r.once==1 && r.most==18);
    puts("  12/12 运行次数并列取小题号");
    tasks[2]=(Practice){0,5,0};
    r=(Study){0};
    road_study(tasks,&r);
    EXPECT(r.most==3 && r.runs==15 && r.once==1);
    return 1;
}
static const Test cases[]={
    {18, "road_reverse", "road", test_road}
};
const Suite road_suite={"road",cases,sizeof cases/sizeof cases[0]};
