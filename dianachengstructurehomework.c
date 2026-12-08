/*
 * dianachengstructurehomework.c
 * 音乐播放器（C 版）—— 按《C版本-音乐播放器实现步骤》分阶段实现
 *
 * 当前进度：第 1 阶段（项目基础搭建） + 第 2 阶段（数据结构定义，至 2.4）
 *
 * 1.1 创建项目文件 / 源文件
 * 1.2 头文件
 * 1.3 常量宏
 * 2.1 Song                     歌曲信息
 * 2.2 ListNode                 链表节点（歌曲列表）
 * 2.3 QueueNode + Queue        队列（播放队列）
 * 2.4 StackNode + Stack        栈（播放历史）
 *
 * 编译：gcc dianachengstructurehomework.c -o dianachengstructurehomework.exe -fexec-charset=GBK
 * 运行：./dianachengstructurehomework.exe
 */

/* ===================== 1.2 头文件 ===================== */
#include <stdio.h>   /* 输入输出：printf、scanf、fgets */
#include <stdlib.h>  /* 动态内存分配：malloc、free */
#include <string.h>  /* 字符串操作：strcpy、strcmp、strlen */
#include <time.h>    /* 随机数：time、srand、rand */

/* ===================== 1.3 常量宏 ===================== */
#define MAX_NAME_LEN    100  /* 歌曲名称最大长度 */
#define MAX_ARTIST_LEN  100  /* 歌手名称最大长度 */
#define MAX_ALBUM_LEN   100  /* 专辑名称最大长度 */

/* ===================== 2.1 歌曲信息 ===================== */
typedef struct {
    char name[MAX_NAME_LEN];     /* 歌曲名称 */
    char artist[MAX_ARTIST_LEN]; /* 歌手 */
    char album[MAX_ALBUM_LEN];   /* 专辑 */
} Song;

/* ===================== 2.2 链表节点（歌曲列表） ===================== */
typedef struct ListNode {
    Song song;             /* 存储歌曲信息 */
    struct ListNode *next; /* 指向下一个节点的指针 */
} ListNode;

/* ===================== 2.3 队列节点与队列（播放队列） ===================== */
typedef struct QueueNode {
    Song song;
    struct QueueNode *next;
} QueueNode;

typedef struct {
    QueueNode *front; /* 队头指针：出队位置 */
    QueueNode *rear;  /* 队尾指针：入队位置 */
    int size;         /* 队列大小 */
} Queue;

/* ===================== 2.4 栈节点与栈（播放历史） ===================== */
typedef struct StackNode {
    Song song;
    struct StackNode *next;
} StackNode;

typedef struct {
    StackNode *top; /* 栈顶指针 */
    int size;       /* 栈大小 */
} Stack;

/* ===================== 阶段自测 =====================
 * 文档要求：编译通过，并创建这些结构体的变量验证语法。
 * 该自测 main 在第 8 阶段整合时会被正式主程序替换。
 */
int main(void) {
    Song song;            /* Song 结构体变量 */
    ListNode *songList;   /* 链表头指针 */
    QueueNode *queueNode; /* 队列节点指针 */
    Queue playQueue;      /* 队列变量 */
    StackNode *stackNode; /* 栈节点指针 */
    Stack playHistory;    /* 栈变量 */

    /* 赋值：验证 Song 字段可访问 */
    strcpy(song.name, "晴天");
    strcpy(song.artist, "周杰伦");
    strcpy(song.album, "叶惠美");

    /* 初始化：验证三种容器结构体的字段可访问 */
    songList = NULL;
    queueNode = NULL;
    playQueue.front = NULL;
    playQueue.rear = NULL;
    playQueue.size = 0;

    stackNode = NULL;
    playHistory.top = NULL;
    playHistory.size = 0;

    printf("第 1 阶段 + 第 2 阶段（1.1 ~ 2.4）编译运行通过\n");
    printf("歌曲示例：%s / %s / %s\n", song.name, song.artist, song.album);
    printf("sizeof(Song)      = %zu 字节\n", sizeof(Song));
    printf("sizeof(ListNode)  = %zu 字节\n", sizeof(ListNode));
    printf("sizeof(QueueNode) = %zu 字节\n", sizeof(QueueNode));
    printf("sizeof(Queue)     = %zu 字节\n", sizeof(Queue));
    printf("sizeof(StackNode) = %zu 字节\n", sizeof(StackNode));
    printf("sizeof(Stack)     = %zu 字节\n", sizeof(Stack));

    printf("链表头：%s，队列长度：%d，历史条数：%d\n",
           songList == NULL ? "空" : "非空",
           playQueue.size,
           playHistory.size);

    (void)queueNode;
    (void)stackNode;

    return 0;
}
