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

static const Test cases[] = {
    {5, "enqueue", "dequeue", test_footprints},
};

const Suite queue_suite = {"queue", cases, sizeof cases / sizeof cases[0]};
