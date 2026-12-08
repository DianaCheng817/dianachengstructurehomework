/*
 * dianachengstructurehomework.c
 * 音乐播放器（C 版）—— 按《C版本-音乐播放器实现步骤》分阶段实现
 *
 * 当前进度：第 1 阶段 + 第 2 阶段（2.1 ~ 2.4） + 第 3 阶段（3.1 ~ 3.4）
 *
 * 1.1 创建项目文件 / 源文件
 * 1.2 头文件
 * 1.3 常量宏
 * 2.1 Song                     歌曲信息
 * 2.2 ListNode                 链表节点（歌曲列表）
 * 2.3 QueueNode + Queue        队列（播放队列）
 * 2.4 StackNode + Stack        栈（播放历史）
 * 3.1 createListNode           创建链表节点
 * 3.2 addSongToList            在链表末尾添加歌曲
 * 3.3 findSongInList           根据名称查找歌曲
 * 3.4 deleteSongFromList       根据名称删除歌曲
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

/* ===================== 3.1 创建链表节点 =====================
 * 功能：为新歌曲申请一个链表节点，数据填好、next 置空
 * 入参：song —— 要存入节点的歌曲信息
 * 返回：成功返回新节点指针；内存不足返回 NULL
 */
ListNode *createListNode(Song song) {
    ListNode *node = (ListNode *)malloc(sizeof(ListNode));

    /* 边界：内存分配失败必须判空，否则后续解引用会崩 */
    if (node == NULL) {
        printf("内存分配失败！\n");
        return NULL;
    }

    node->song = song;   /* 结构体整体赋值，把歌曲信息复制进来 */
    node->next = NULL;   /* 新节点暂时是链尾，next 置空 */

    return node;
}

/* ===================== 3.2 在链表末尾添加歌曲 =====================
 * 功能：把一首歌挂到链表最后
 * 入参：head —— 链表头指针的地址（二级指针，链表为空时要能改到头指针）
 *       song —— 要添加的歌曲
 * 返回：无
 */
void addSongToList(ListNode **head, Song song) {
    ListNode *newNode;
    ListNode *current;

    /* 入参校验：头指针的地址不能为空 */
    if (head == NULL) return;

    newNode = createListNode(song);
    if (newNode == NULL) return; /* 建节点失败，直接返回 */

    if (*head == NULL) {
        /* 链表为空：新节点就是头节点 */
        *head = newNode;
    } else {
        /* 链表非空：走到最后一个节点，把新节点接在它后面 */
        current = *head;
        while (current->next != NULL) {
            current = current->next;
        }
        current->next = newNode;
    }

    printf("歌曲 \"%s\" 添加成功！\n", song.name);
}

/* ===================== 3.3 根据名称查找歌曲 =====================
 * 功能：在链表中按歌曲名称查找节点
 * 入参：head —— 链表头指针；name —— 要查找的歌曲名称
 * 返回：找到返回该节点指针；未找到返回 NULL
 */
ListNode *findSongInList(ListNode *head, const char *name) {
    ListNode *current = head;

    /* 入参校验 */
    if (name == NULL) return NULL;

    /* 遍历：从头到尾逐个比较，strcmp 返回 0 表示两个字符串相等 */
    while (current != NULL) {
        if (strcmp(current->song.name, name) == 0) {
            return current; /* 找到 */
        }
        current = current->next;
    }

    return NULL; /* 走完整条链表都没找到 */
}

/* ===================== 3.4 根据名称删除歌曲 =====================
 * 功能：在链表中删掉名称匹配的节点并释放内存
 * 入参：head —— 链表头指针的地址（要删头节点时必须能改到它）
 *       name —— 要删除的歌曲名称
 * 返回：1 表示删除成功；0 表示删除失败（空表 / 未找到 / 入参非法）
 */
int deleteSongFromList(ListNode **head, const char *name) {
    ListNode *current;
    ListNode *prev = NULL;

    /* 入参校验 */
    if (head == NULL || name == NULL) return 0;

    /* 边界：空链表 */
    if (*head == NULL) {
        printf("歌曲列表为空！\n");
        return 0;
    }

    current = *head;

    /* 特殊情况一：要删的就是头节点，直接让头指针后移 */
    if (strcmp(current->song.name, name) == 0) {
        *head = current->next;   /* 头指针指向第二个节点 */
        free(current);           /* 释放原头节点 */
        printf("歌曲 \"%s\" 删除成功！\n", name);
        return 1;
    }

    /* 一般情况：prev 记前驱，current 向后找目标 */
    while (current != NULL && strcmp(current->song.name, name) != 0) {
        prev = current;
        current = current->next;
    }

    /* 边界：走到表尾仍没找到（current 已是 NULL，不能再解引用） */
    if (current == NULL) {
        printf("未找到歌曲 \"%s\"！\n", name);
        return 0;
    }

    /* 让前驱跨过当前节点，再释放当前节点 */
    prev->next = current->next;
    free(current);
    printf("歌曲 \"%s\" 删除成功！\n", name);

    return 1;
}


/* ===================== 阶段自测 main =====================
 * 文档要求：每写完一段就编译测试。
 * 这里验证 3.1 ~ 3.4：建节点、挂节点、查节点、删节点。
 * 该自测 main 在第 8 阶段整合时会被正式主程序替换。
 */
int main(void) {
    ListNode *songList = NULL; /* 歌曲列表（链表）头指针 */
    ListNode *found;           /* 查找结果 */
    ListNode *current;
    ListNode *temp;
    int index;
    Song song;

    /* ---------- 测试 3.1 + 3.2：添加三首歌 ---------- */
    strcpy(song.name, "晴天");
    strcpy(song.artist, "周杰伦");
    strcpy(song.album, "叶惠美");
    addSongToList(&songList, song);

    strcpy(song.name, "七里香");
    strcpy(song.artist, "周杰伦");
    strcpy(song.album, "七里香");
    addSongToList(&songList, song);

    strcpy(song.name, "夜曲");
    strcpy(song.artist, "周杰伦");
    strcpy(song.album, "十一月的萧邦");
    addSongToList(&songList, song);

    /* ---------- 打印链表，确认挂接顺序 ---------- */
    printf("\n---------- 当前歌曲列表 ----------\n");
    index = 1;
    for (current = songList; current != NULL; current = current->next) {
        printf("%d. %s / %s / %s\n",
               index++,
               current->song.name,
               current->song.artist,
               current->song.album);
    }

    /* ---------- 测试 3.3：查找存在的歌 ---------- */
    found = findSongInList(songList, "七里香");
    if (found != NULL) {
        printf("\n查找 \"七里香\"：找到 → %s / %s / %s\n",
               found->song.name, found->song.artist, found->song.album);
    } else {
        printf("\n查找 \"七里香\"：未找到\n");
    }

    /* ---------- 测试 3.3：查找不存在的歌 ---------- */
    found = findSongInList(songList, "不存在的歌");
    if (found != NULL) {
        printf("查找 \"不存在的歌\"：找到 → %s\n", found->song.name);
    } else {
        printf("查找 \"不存在的歌\"：未找到（返回 NULL，符合预期）\n");
    }

    /* ---------- 测试空链表查找 ---------- */
    found = findSongInList(NULL, "晴天");
    printf("空链表查找：%s\n", found == NULL ? "返回 NULL，符合预期" : "异常");

    /* ---------- 测试 3.4：删除头节点 ---------- */
    printf("\n---------- 删除测试 ----------\n");
    deleteSongFromList(&songList, "晴天");
    printf("删完头节点后链表首元素：%s\n",
           songList == NULL ? "空" : songList->song.name);

    /* ---------- 测试 3.4：删除中间节点 ---------- */
    deleteSongFromList(&songList, "七里香");

    /* ---------- 测试 3.4：删除不存在的歌（剩 夜曲） ---------- */
    deleteSongFromList(&songList, "晴天");

    /* ---------- 测试 3.4：删除尾节点 ---------- */
    deleteSongFromList(&songList, "夜曲");
    printf("全部删完后链表：%s\n", songList == NULL ? "空（符合预期）" : "非空（异常）");

    /* ---------- 测试 3.4：空链表删除 ---------- */
    deleteSongFromList(&songList, "夜曲");

    /* ---------- 释放链表内存，防止内存泄漏 ---------- */
    current = songList;
    while (current != NULL) {
        temp = current;
        current = current->next;
        free(temp);
    }

    printf("\n第 1 阶段 + 第 2 阶段 + 第 3 阶段（至 3.4）测试完成，内存已释放。\n");

    return 0;
}
