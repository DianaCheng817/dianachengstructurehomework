/*
 * dianachengstructurehomework.c
 * 音乐播放器（C 版）—— 按《C版本-音乐播放器实现步骤》分阶段实现
 *
 * 当前进度：第 1 ~ 8 阶段全部完成（链表 / 队列 / 栈 / 辅助 / 菜单 / 主循环整合）
 * 第 5 阶段（播放历史）：用“两个队列模拟一个栈”实现（替代文档的链式栈写法）
 *
 * 1.1 创建项目文件 / 源文件
 * 1.2 头文件
 * 1.3 常量宏
 * 2.1 Song                     歌曲信息
 * 2.2 ListNode                 链表节点（歌曲列表）
 * 2.3 QueueNode + Queue        队列（播放队列）
 * 2.4 Stack                    栈（播放历史，由两个 Queue 模拟）
 * 3.1 createListNode           创建链表节点
 * 3.2 addSongToList            在链表末尾添加歌曲
 * 3.3 findSongInList           根据名称查找歌曲
 * 3.4 deleteSongFromList       根据名称删除歌曲
 * 3.5 displayAllSongs          显示所有歌曲（按显示列宽对齐，见 3.0 说明）
 * 3.6 modifySongInList         修改歌曲信息（名称/歌手/专辑三项都改）
 * 4.1 initQueue                初始化队列
 * 4.2 enqueue                  入队（加入播放队列）
 * 4.3 dequeue                  出队（播放下一首）
 * 4.4 displayQueue             显示播放队列
 * 4.5 clearQueue               清空队列
 * 5.1 initStack                初始化栈（两个队列都初始化）
 * 5.2 push                     入栈：记录一次播放
 * 5.3 pop                      出栈：撤销最近一条记录
 * 5.3b peekStack               取栈顶不弹出
 * 5.4 displayStack             显示播放历史（最新在最上面）
 * 5.5 clearStack               清空栈
 * 6.1 inputSong                键盘输入歌曲信息
 * 6.2 getListLength            获取歌曲数量
 * 6.3 getRandomSong/shuffleQueue  随机播放与打乱播放队列
 * 7.1 showMainMenu / 7.2 showSongMenu / showQueueMenu  菜单
 * 8   main 主循环整合（歌曲管理、队列管理、播放、历史、随机播放）
 *
 * 可选：3.7 sortSongsByName 按名称冒泡排序（文档标注“暂未学习”，已一并实现）
 *
 * 编译（Windows + MinGW）：
 *   gcc dianachengstructurehomework.c -o dianachengstructurehomework.exe -fexec-charset=GBK
 * 若用 Code::Blocks 自带 MinGW（gcc 4.9.2），需额外指定汇编器所在目录：
 *   gcc -B "C:/Program Files (x86)/CodeBlocks/MinGW/bin/" ... -fexec-charset=GBK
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

/* ===================== 2.4 栈（播放历史） =====================
 * 说明：文档原文用“链式栈”（StackNode + top 指针）实现播放历史。
 *       这里改为用 **两个队列模拟一个栈**：
 *         数据队列 in  —— 所有元素按入栈顺序放在这里
 *         中转队列 tmp —— 出栈时把 in 里除最后一个以外的元素搬过来
 *       两队列栈的关键：入栈 = in 入队；出栈 = 把 in 中前 n-1 个
 *       搬到 tmp，剩下那个就是栈顶，取走后交换 in 与 tmp。
 *       （链表栈的原写法已弃用，需要对照可看 Git 历史提交 e652935）
 */
typedef struct {
    Queue in;    /* 数据队列：栈里的元素都在这 */
    Queue tmp;   /* 中转队列：出栈 / 取栈顶时临时存放 */
    int size;    /* 栈内元素个数，应始终等于 in.size */
} Stack;

/* ===================== 3.0 通用小工具 =====================
 * 文档原文没有这一节。加它是为了解决原文代码里两个实际问题：
 *   1) 用 printf("%-30s") 排版时，宽度按“字节”算，而中文在 GBK 下占
 *      2 字节、UTF-8 下占 3 字节，显示却只占 2 列 —— 于是表格必然错位；
 *   2) 用 fgets 读输入时，超长输入会把残余字符留在缓冲区，影响下一次读。
 * 下面三个函数分别负责：算显示列宽、按列宽左对齐输出、安全读一行。
 */

/* 判断当前可执行文件里的中文是 2 字节（GBK）还是 3 字节（UTF-8） */
static int cjkBytes(void) {
    return (strlen("中") == 3) ? 3 : 2;
}

/* 计算字符串在终端里占的显示列数：ASCII 记 1 列，中文记 2 列 */
static int displayWidth(const char *s) {
    int width = 0;
    int step = cjkBytes();
    const unsigned char *p = (const unsigned char *)s;

    if (s == NULL) return 0;
    while (*p != '\0') {
        if (*p < 0x80) {
            width += 1;   /* 半角字符占 1 列 */
            p += 1;
        } else {
            width += 2;   /* 全角字符占 2 列 */
            p += step;    /* 按编码实际字节数跳过 */
        }
    }
    return width;
}

/* 输出字符串，并用空格补齐到指定显示列宽（等价于按“列”生效的 %-Ns） */
static void printPadded(const char *s, int width) {
    int used;
    int i;

    if (s == NULL) s = "";
    fputs(s, stdout);
    used = displayWidth(s);
    for (i = used; i < width; i++) {
        putchar(' ');
    }
}

/* 安全读一行：去掉换行符，并丢弃超出缓冲区长度的残余字符 */
static void readInput(char *buf, int size) {
    int c;

    if (buf == NULL || size <= 0) return;

    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';   /* 读到 EOF，按空串处理 */
        return;
    }

    if (strchr(buf, '\n') == NULL) {
        /* 行太长，缓冲区没装下换行符：把这一行剩下的字符读掉 */
        while ((c = getchar()) != '\n' && c != EOF) {
            /* 丢弃 */
        }
    } else {
        buf[strcspn(buf, "\n")] = '\0';
    }
}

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


/* ===================== 3.5 显示所有歌曲 =====================
 * 功能：把链表里所有歌曲按表格打印出来
 * 入参：head —— 链表头指针
 * 返回：无
 * 改进点：原文用 printf("%-30s") 直接排版，中文一定错位；
 *         这里改用 printPadded 按“显示列宽”补齐，中英文都能对齐。
 */
void displayAllSongs(ListNode *head) {
    ListNode *current;
    int index = 1;
    char num[16];

    printf("\n================ 歌曲列表 ================\n");

    if (head == NULL) {
        printf("（列表为空）\n");
        printf("==========================================\n\n");
        return;
    }

    /* 表头：6 列序号 + 32 列名称 + 22 列歌手 + 30 列专辑 */
    printPadded("序号", 6);
    printPadded("歌曲名称", 32);
    printPadded("歌手", 22);
    printPadded("专辑", 30);
    printf("\n");
    printf("--------------------------------------------------------------------\n");

    for (current = head; current != NULL; current = current->next) {
        snprintf(num, sizeof(num), "%d", index++);
        printPadded(num, 6);
        printPadded(current->song.name, 32);
        printPadded(current->song.artist, 22);
        printPadded(current->song.album, 30);
        printf("\n");
    }

    printf("--------------------------------------------------------------------\n");
    printf("共 %d 首歌曲\n\n", index - 1);
}

/* ===================== 3.6 修改歌曲信息 =====================
 * 功能：按名称找到歌曲，逐项修改名称 / 歌手 / 专辑
 * 入参：head —— 链表头指针（只改节点内的数据，不需要动指针本身，
 *       所以这里用一级指针即可，原文用 ListNode* 也是对的）
 *       name —— 要修改的歌曲名称
 * 返回：1 修改成功；0 未找到或入参非法
 * 改进点：原文只实现了“名称”一项，歌手和专辑用注释省略了，这里补齐三项；
 *         输入统一走 readInput，超长输入不会污染下一次读取。
 */
int modifySongInList(ListNode *head, const char *name) {
    ListNode *node;
    char buf[256];

    if (name == NULL) return 0;

    node = findSongInList(head, name);
    if (node == NULL) {
        printf("未找到歌曲 \"%s\"！\n", name);
        return 0;
    }

    printf("\n当前歌曲信息：\n");
    printf("  名称：%s\n", node->song.name);
    printf("  歌手：%s\n", node->song.artist);
    printf("  专辑：%s\n", node->song.album);
    printf("（直接回车表示保持原值）\n\n");

    printf("新名称：");
    readInput(buf, sizeof(buf));
    if (buf[0] != '\0') {
        if (strlen(buf) >= MAX_NAME_LEN) {
            printf("  提示：名称超过 %d 字节，已截断保存\n", MAX_NAME_LEN - 1);
        }
        strncpy(node->song.name, buf, MAX_NAME_LEN - 1);
        node->song.name[MAX_NAME_LEN - 1] = '\0'; /* 保证结尾有 '\0' */
    }

    printf("新歌手：");
    readInput(buf, sizeof(buf));
    if (buf[0] != '\0') {
        if (strlen(buf) >= MAX_ARTIST_LEN) {
            printf("  提示：歌手名超过 %d 字节，已截断保存\n", MAX_ARTIST_LEN - 1);
        }
        strncpy(node->song.artist, buf, MAX_ARTIST_LEN - 1);
        node->song.artist[MAX_ARTIST_LEN - 1] = '\0';
    }

    printf("新专辑：");
    readInput(buf, sizeof(buf));
    if (buf[0] != '\0') {
        if (strlen(buf) >= MAX_ALBUM_LEN) {
            printf("  提示：专辑名超过 %d 字节，已截断保存\n", MAX_ALBUM_LEN - 1);
        }
        strncpy(node->song.album, buf, MAX_ALBUM_LEN - 1);
        node->song.album[MAX_ALBUM_LEN - 1] = '\0';
    }

    printf("修改完成！\n");
    return 1;
}

/* ===================== 3.7 按名称排序（可选，文档标注“暂未学习”） =====================
 * 功能：把歌曲列表按名称升序排列（冒泡排序）
 * 入参：head —— 链表头指针
 * 返回：无
 * 改进点：文档原版签名是 sortSongsByName(ListNode **head)，用二级指针却没真正改头指针，
 *         无意义；这里改成 ListNode *，只交换节点里的 Song 数据，链表结构不动。
 * 复杂度：O(n^2) 比较、O(1) 额外空间（只交换数据）。
 */
void sortSongsByName(ListNode *head) {
    ListNode *p;
    ListNode *q;
    Song temp;
    int swapped;
    int count = 0;

    if (head == NULL || head->next == NULL) {
        /* 空表或只有一个元素，天然有序 */
        if (head != NULL) count = 1;
        printf("歌曲列表无需排序（共 %d 首）。\n", count);
        return;
    }

    /* 冒泡：每轮把当前未排序区间里“名称最大”的冒到末尾 */
    do {
        swapped = 0;
        for (p = head; p->next != NULL; p = p->next) {
            q = p->next;
            if (strcmp(p->song.name, q->song.name) > 0) {
                temp = p->song;      /* 只交换数据，不打断指针链 */
                p->song = q->song;
                q->song = temp;
                swapped = 1;
            }
        }
    } while (swapped);

    for (p = head; p != NULL; p = p->next) count++;
    printf("歌曲列表已按名称升序排列（共 %d 首）。\n", count);
}

/* ===================== 4.1 初始化队列 =====================
 * 功能：把队头、队尾、长度全部置空/置零
 * 入参：queue —— 队列指针
 * 返回：无
 */
void initQueue(Queue *queue) {
    if (queue == NULL) return;   /* 入参校验 */

    queue->front = NULL;
    queue->rear = NULL;
    queue->size = 0;
}

/* ---- 内部静默版入队 / 出队 ----
 * 只做结构操作、不打印任何提示。给第 5 阶段的“两个队列模拟栈”复用：
 * 栈内部搬数据时如果也打印“已加入播放队列”，输出会一片混乱。
 */
static int enqueueQuiet(Queue *queue, Song song) {
    QueueNode *newNode;

    if (queue == NULL) return 0;

    newNode = (QueueNode *)malloc(sizeof(QueueNode));
    if (newNode == NULL) return 0;

    newNode->song = song;
    newNode->next = NULL;

    if (queue->rear == NULL) {
        queue->front = newNode;
        queue->rear = newNode;
    } else {
        queue->rear->next = newNode;
        queue->rear = newNode;
    }

    queue->size++;
    return 1;
}

static int dequeueQuiet(Queue *queue, Song *song) {
    QueueNode *temp;

    if (queue == NULL || song == NULL) return 0;
    if (queue->front == NULL) return 0;

    temp = queue->front;
    *song = temp->song;
    queue->front = temp->next;
    if (queue->front == NULL) {
        queue->rear = NULL;
    }

    free(temp);
    queue->size--;
    return 1;
}

/* ===================== 4.2 入队（加入播放队列） =====================
 * 功能：把一首歌追加到队尾
 * 入参：queue —— 队列指针；song —— 要入队的歌曲
 * 返回：无
 */
void enqueue(Queue *queue, Song song) {
    if (queue == NULL) return;   /* 入参校验 */

    if (!enqueueQuiet(queue, song)) {   /* 边界：内存不足 */
        printf("内存分配失败，入队失败！\n");
        return;
    }

    printf("歌曲 \"%s\" 已加入播放队列（当前 %d 首）\n", song.name, queue->size);
}

/* ===================== 4.3 出队（播放下一首） =====================
 * 功能：从队头取出一首歌，通过输出参数带回
 * 入参：queue —— 队列指针；song —— 用来接收歌曲信息的地址
 * 返回：1 出队成功；0 队列为空或入参非法
 */
int dequeue(Queue *queue, Song *song) {
    if (queue == NULL || song == NULL) return 0;

    /* 边界：空队列，不能取 */
    if (queue->front == NULL) {
        printf("播放队列为空！\n");
        return 0;
    }

    return dequeueQuiet(queue, song);
}

/* ===================== 4.4 显示播放队列 =====================
 * 功能：从队头到队尾打印队列内容（不改变队列）
 * 入参：queue —— 队列指针
 * 返回：无
 * 改进点：与 3.5 一致，按显示列宽对齐，中文不再错位。
 */
void displayQueue(Queue *queue) {
    QueueNode *current;
    int index = 1;
    char num[16];

    printf("\n============== 播放队列 ==============\n");

    if (queue == NULL) {
        printf("（队列指针为空）\n");
        printf("======================================\n\n");
        return;
    }

    if (queue->front == NULL) {
        printf("（队列为空）\n");
        printf("======================================\n\n");
        return;
    }

    printPadded("序号", 6);
    printPadded("歌曲名称", 32);
    printPadded("歌手", 22);
    printPadded("专辑", 30);
    printf("\n");
    printf("--------------------------------------------------------------------\n");

    for (current = queue->front; current != NULL; current = current->next) {
        snprintf(num, sizeof(num), "%d", index++);
        printPadded(num, 6);
        printPadded(current->song.name, 32);
        printPadded(current->song.artist, 22);
        printPadded(current->song.album, 30);
        printf("\n");
    }

    printf("--------------------------------------------------------------------\n");
    printf("队列中共 %d 首歌曲（队头在上面）\n\n", queue->size);
}

/* ===================== 4.5 清空队列 =====================
 * 功能：释放队列里所有节点，并把队列恢复成初始状态
 * 入参：queue —— 队列指针
 * 返回：无
 */
void clearQueue(Queue *queue) {
    QueueNode *temp;

    if (queue == NULL) return;   /* 入参校验 */

    while (queue->front != NULL) {
        temp = queue->front;
        queue->front = temp->next;
        free(temp);              /* 逐个释放，避免内存泄漏 */
    }

    queue->rear = NULL;
    queue->size = 0;
}

/* ===================== 第五阶段：两个队列模拟一个栈（播放历史） =====================
 * 核心思路（面试常考）：
 *   - 入栈 push：新元素直接进 in 队列的队尾 —— O(1)
 *   - 出栈 pop ：in 里除最后一个以外，全部搬到 tmp；剩下的那个就是栈顶，
 *                出队它就是“弹栈”，然后把 in 和 tmp 交换，让数据回到 in —— O(n)
 *   - 栈是“后进先出”，而队列是“先进先出”，所以每次弹栈都要把队尾那个翻出来。
 */

/* ===================== 5.1 初始化栈 =====================
 * 功能：把 in、tmp 两个队列都初始化，size 归零
 */
void initStack(Stack *stack) {
    if (stack == NULL) return;

    initQueue(&stack->in);
    initQueue(&stack->tmp);
    stack->size = 0;
}

/* ===================== 5.2 入栈（记录一次播放） =====================
 * 功能：把刚播放的歌曲压入播放历史
 * 返回：1 成功；0 失败
 */
int push(Stack *stack, Song song) {
    if (stack == NULL) return 0;

    if (!enqueueQuiet(&stack->in, song)) {
        printf("内存分配失败，记录播放历史失败！\n");
        return 0;
    }

    stack->size++;
    return 1;
}

/* ===================== 5.3 出栈（撤销最近一次记录） =====================
 * 功能：弹出最近一次播放记录，通过输出参数带回
 * 返回：1 成功；0 历史为空或入参非法
 */
int pop(Stack *stack, Song *song) {
    Song tempSong;
    Queue swapped;
    int i;

    if (stack == NULL || song == NULL) return 0;

    /* 边界：空栈 */
    if (stack->size == 0) {
        printf("播放历史为空！\n");
        return 0;
    }

    /* 第 1 步：把 in 里前 size-1 个元素搬到 tmp */
    for (i = 0; i < stack->size - 1; i++) {
        if (!dequeueQuiet(&stack->in, &tempSong)) return 0;
        if (!enqueueQuiet(&stack->tmp, tempSong)) return 0;
    }

    /* 第 2 步：in 里剩下的唯一元素就是栈顶，出队它即完成弹栈 */
    if (!dequeueQuiet(&stack->in, song)) return 0;

    /* 第 3 步：交换 in 与 tmp，让数据重新回到 in（此时 in 为空壳） */
    swapped = stack->in;
    stack->in = stack->tmp;
    stack->tmp = swapped;

    stack->size--;
    return 1;
}

/* ===================== 5.3b 取栈顶但不弹出 =====================
 * 功能：看一眼最近播放的是哪首，不改变历史
 * 实现：借 tmp 把顺序翻一遍取出栈顶，再把所有元素搬回 in，保持顺序不变
 * 返回：1 成功；0 历史为空
 */
int peekStack(Stack *stack, Song *song) {
    Song tempSong;
    int i;

    if (stack == NULL || song == NULL) return 0;
    if (stack->size == 0) {
        printf("播放历史为空！\n");
        return 0;
    }

    /* 前 size-1 个先寄存在 tmp */
    for (i = 0; i < stack->size - 1; i++) {
        if (!dequeueQuiet(&stack->in, &tempSong)) return 0;
        if (!enqueueQuiet(&stack->tmp, tempSong)) return 0;
    }

    /* 取出栈顶 */
    if (!dequeueQuiet(&stack->in, song)) return 0;

    /* 还原顺序：先把 tmp 里的元素按原顺序搬回 in，再把栈顶补到队尾
     * （顺序反了就会把历史的先后次序整体翻转，这是这类实现最容易踩的坑） */
    while (dequeueQuiet(&stack->tmp, &tempSong)) {
        enqueueQuiet(&stack->in, tempSong);
    }
    enqueueQuiet(&stack->in, *song);

    return 1;
}

/* ===================== 5.4 显示播放历史（不删除） =====================
 * 功能：按“最近播放在最上面”的顺序打印历史
 * 说明：in 里存的是从旧到新，所以倒着遍历才是栈的顺序
 */
void displayStack(Stack *stack) {
    QueueNode *current;
    Song *songs;
    int n;
    int i;
    char num[16];

    printf("\n============= 播放历史 =============\n");

    if (stack == NULL) {
        printf("（栈指针为空）\n");
        printf("====================================\n\n");
        return;
    }

    n = stack->size;
    if (n == 0) {
        printf("（历史为空）\n");
        printf("====================================\n\n");
        return;
    }

    /* 先把 in 里的元素按 旧→新 抄进数组，再倒序打印 */
    songs = (Song *)malloc((size_t)n * sizeof(Song));
    if (songs == NULL) {
        printf("内存分配失败，无法显示历史！\n");
        return;
    }

    i = 0;
    for (current = stack->in.front; current != NULL && i < n; current = current->next) {
        songs[i++] = current->song;
    }

    printPadded("序号", 6);
    printPadded("歌曲名称", 32);
    printPadded("歌手", 22);
    printPadded("专辑", 30);
    printf("\n");
    printf("--------------------------------------------------------------------\n");

    for (i = n - 1; i >= 0; i--) {   /* 倒序：最后压入的在最上面 */
        snprintf(num, sizeof(num), "%d", n - i);
        printPadded(num, 6);
        printPadded(songs[i].name, 32);
        printPadded(songs[i].artist, 22);
        printPadded(songs[i].album, 30);
        printf("\n");
    }

    printf("--------------------------------------------------------------------\n");
    printf("历史记录共 %d 条（最新在最上面）\n\n", n);

    free(songs);
}

/* ===================== 5.5 清空栈 =====================
 * 功能：释放两个队列里所有节点
 */
void clearStack(Stack *stack) {
    if (stack == NULL) return;

    clearQueue(&stack->in);
    clearQueue(&stack->tmp);
    stack->size = 0;
}

/* ===================== 6.1 输入歌曲信息 =====================
 * 功能：从键盘读入一首歌的名称、歌手、专辑
 * 入参：无
 * 返回：填好数据的 Song 结构体
 * 改进点：原文直接用 fgets(song.name, MAX_NAME_LEN) 读进字段，
 *         没有处理“输入超过字段长度时残留字符”的问题；
 *         这里先读进 256 字节的临时缓冲区，再截断复制。
 */
Song inputSong(void) {
    Song song;
    char buf[256];

    /* 先整体清零，避免未赋值字节里藏着垃圾数据 */
    memset(&song, 0, sizeof(song));

    printf("请输入歌曲名称：");
    readInput(buf, sizeof(buf));
    if (strlen(buf) >= MAX_NAME_LEN) {
        printf("  提示：名称过长，已截断保存\n");
    }
    strncpy(song.name, buf, MAX_NAME_LEN - 1);
    song.name[MAX_NAME_LEN - 1] = '\0';

    printf("请输入歌手：");
    readInput(buf, sizeof(buf));
    if (strlen(buf) >= MAX_ARTIST_LEN) {
        printf("  提示：歌手名过长，已截断保存\n");
    }
    strncpy(song.artist, buf, MAX_ARTIST_LEN - 1);
    song.artist[MAX_ARTIST_LEN - 1] = '\0';

    printf("请输入专辑：");
    readInput(buf, sizeof(buf));
    if (strlen(buf) >= MAX_ALBUM_LEN) {
        printf("  提示：专辑名过长，已截断保存\n");
    }
    strncpy(song.album, buf, MAX_ALBUM_LEN - 1);
    song.album[MAX_ALBUM_LEN - 1] = '\0';

    return song;
}

/* ===================== 6.2 获取链表长度 =====================
 * 功能：数一下歌曲列表里有多少个节点
 * 入参：head —— 链表头指针
 * 返回：节点个数（空链表返回 0）
 */
int getListLength(ListNode *head) {
    int count = 0;
    ListNode *current = head;

    while (current != NULL) {
        count++;
        current = current->next;
    }

    return count;
}

/* ===================== 6.3 随机播放 =====================
 * 6.3.1 从歌曲列表随机取一首（真正的“随机播放”）
 * 功能：在 [0, 链表长度) 之间取一个随机下标，走到对应节点取歌
 * 入参：head —— 链表头指针；out —— 用来接收歌曲
 * 返回：1 取到；0 链表为空或入参非法
 * 注意：调用前必须先 srand((unsigned)time(NULL))，否则每次运行结果一样。
 */
int getRandomSong(ListNode *head, Song *out) {
    int length;
    int target;
    int index = 0;
    ListNode *current;

    if (head == NULL || out == NULL) return 0;

    length = getListLength(head);
    if (length <= 0) return 0;

    target = rand() % length;   /* 0 ~ length-1 的随机下标 */

    for (current = head; current != NULL; current = current->next) {
        if (index == target) {
            *out = current->song;
            return 1;
        }
        index++;
    }

    return 0;   /* 理论上走不到这里，保险起见返回失败 */
}

/* 6.3.2 打乱播放队列（Fisher-Yates 洗牌）
 * 功能：把队列里的歌曲顺序随机重排
 * 入参：queue —— 队列指针
 * 返回：无
 * 改进点：原文把这一步写在“6.3 随机选择歌曲”标题下，实际做的却是洗牌，
 *         标题与代码不符；这里拆成两个函数，各司其职。
 */
void shuffleQueue(Queue *queue) {
    int size;
    int i;
    Song temp;
    Song *songs;
    QueueNode *current;

    if (queue == NULL) return;

    if (queue->front == NULL || queue->size <= 1) {
        printf("播放队列为空或只有一首歌曲，无需打乱！\n");
        return;
    }

    size = queue->size;

    /* 借助一个临时数组做洗牌，比在链表上交换指针简单得多 */
    songs = (Song *)malloc((size_t)size * sizeof(Song));
    if (songs == NULL) {
        printf("内存分配失败，打乱失败！\n");
        return;
    }

    current = queue->front;
    for (i = 0; i < size; i++) {
        songs[i] = current->song;
        current = current->next;
    }

    /* Fisher-Yates：从后往前，每个位置和它前面（含自己）的随机位置交换 */
    for (i = size - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        temp = songs[i];
        songs[i] = songs[j];
        songs[j] = temp;
    }

    /* 清空原队列，再把打乱后的数组重新入队（这里不打印提示，避免刷屏） */
    clearQueue(queue);
    for (i = 0; i < size; i++) {
        QueueNode *newNode = (QueueNode *)malloc(sizeof(QueueNode));
        if (newNode == NULL) {
            printf("内存分配失败，打乱未完成！\n");
            break;
        }
        newNode->song = songs[i];
        newNode->next = NULL;
        if (queue->rear == NULL) {
            queue->front = newNode;
            queue->rear = newNode;
        } else {
            queue->rear->next = newNode;
            queue->rear = newNode;
        }
        queue->size++;
    }

    free(songs);
    printf("播放队列已随机打乱！\n");
}

/* ===================== 7.1 主菜单 ===================== */
static void showMainMenu(void) {
    printf("\n========== 音乐播放器 ==========\n");
    printf("1. 歌曲管理\n");
    printf("2. 播放队列管理\n");
    printf("3. 播放历史查看\n");
    printf("4. 播放歌曲（从队列中播放）\n");
    printf("5. 随机播放（从歌曲列表中随机选择）\n");
    printf("0. 退出程序\n");
    printf("================================\n");
    printf("请选择操作：");
}

/* ===================== 7.2 歌曲管理子菜单 ===================== */
static void showSongMenu(void) {
    printf("\n========== 歌曲管理 ==========\n");
    printf("1. 添加歌曲\n");
    printf("2. 删除歌曲\n");
    printf("3. 修改歌曲\n");
    printf("4. 查询歌曲\n");
    printf("5. 显示所有歌曲\n");
    printf("6. 按名称排序\n");
    printf("0. 返回主菜单\n");
    printf("================================\n");
    printf("请选择操作：");
}

/* ===================== 7.2 播放队列管理子菜单 ===================== */
static void showQueueMenu(void) {
    printf("\n========== 播放队列管理 ==========\n");
    printf("1. 添加歌曲到播放队列\n");
    printf("2. 显示播放队列\n");
    printf("3. 清空播放队列\n");
    printf("4. 随机打乱播放队列\n");
    printf("0. 返回主菜单\n");
    printf("================================\n");
    printf("请选择操作：");
}

/* 读一个菜单选项：走 readInput 读整行再 sscanf，避免 scanf("%d") 残留换行 */
static int readChoice(void) {
    char buf[64];
    int n;

    readInput(buf, sizeof(buf));
    if (sscanf(buf, "%d", &n) != 1) {
        return -1;   /* 非数字输入，交给调用方按“无效选择”处理 */
    }
    return n;
}

/* 打印一首歌的详情（播放 / 查询共用） */
static void printSongDetail(const Song *song) {
    if (song == NULL) return;
    printf("  名称：%s\n", song->name);
    printf("  歌手：%s\n", song->artist);
    printf("  专辑：%s\n", song->album);
}

/* ===================== 第八阶段：主程序整合 =====================
 * 主循环驱动：主菜单 → 歌曲管理 / 队列管理两个子菜单，
 * 播放队列取出的歌与随机播放选中的歌都写入播放历史（栈）。
 * 改进点：
 *   1) 原文用 goto 跳出双层循环，这里改成 back 标志位 + break，逻辑更清晰；
 *   2) 原文“随机播放”错调了 shuffleQueue，这里改用 getRandomSong；
 *   3) 原文 sortSongsByName(&songList) 传了二级指针，实际函数是一级指针，已修正；
 *   4) 菜单输入统一走 readInput，不再混用 scanf("%d") + getchar()。
 */
int main(void) {
    ListNode *songList = NULL;   /* 歌曲列表（链表）头指针 */
    ListNode *found;
    Queue playQueue;             /* 播放队列 */
    Stack playHistory;           /* 播放历史（两个队列模拟的栈） */
    int mainChoice;
    int songChoice;
    int queueChoice;
    Song song;

    initQueue(&playQueue);
    initStack(&playHistory);
    srand((unsigned int)time(NULL));

    printf("欢迎使用音乐播放器！\n");

    while (1) {
        showMainMenu();
        mainChoice = readChoice();

        switch (mainChoice) {
        case 1: {   /* 歌曲管理 */
            int back = 0;
            while (!back) {
                showSongMenu();
                songChoice = readChoice();

                switch (songChoice) {
                case 1:   /* 添加歌曲 */
                    song = inputSong();
                    addSongToList(&songList, song);
                    break;

                case 2: { /* 删除歌曲 */
                    char name[MAX_NAME_LEN];
                    printf("请输入要删除的歌曲名称：");
                    readInput(name, sizeof(name));
                    deleteSongFromList(&songList, name);
                    break;
                }

                case 3: { /* 修改歌曲 */
                    char name[MAX_NAME_LEN];
                    printf("请输入要修改的歌曲名称：");
                    readInput(name, sizeof(name));
                    modifySongInList(songList, name);
                    break;
                }

                case 4: { /* 查询歌曲 */
                    char name[MAX_NAME_LEN];
                    printf("请输入要查询的歌曲名称：");
                    readInput(name, sizeof(name));
                    found = findSongInList(songList, name);
                    if (found != NULL) {
                        printf("\n找到歌曲：\n");
                        printSongDetail(&found->song);
                    } else {
                        printf("未找到歌曲 \"%s\"！\n", name);
                    }
                    break;
                }

                case 5:   /* 显示所有歌曲 */
                    displayAllSongs(songList);
                    break;

                case 6:   /* 按名称排序 */
                    sortSongsByName(songList);
                    break;

                case 0:
                    back = 1;
                    break;

                default:
                    printf("无效的选择，请重新输入！\n");
                    break;
                }
            }
            break;
        }

        case 2: {   /* 播放队列管理 */
            int back = 0;
            while (!back) {
                showQueueMenu();
                queueChoice = readChoice();

                switch (queueChoice) {
                case 1: { /* 添加到播放队列 */
                    char name[MAX_NAME_LEN];
                    printf("请输入要添加到播放队列的歌曲名称：");
                    readInput(name, sizeof(name));
                    found = findSongInList(songList, name);
                    if (found != NULL) {
                        enqueue(&playQueue, found->song);
                    } else {
                        printf("未找到歌曲 \"%s\"！请先在歌曲管理中添加该歌曲。\n", name);
                    }
                    break;
                }

                case 2:   /* 显示播放队列 */
                    displayQueue(&playQueue);
                    break;

                case 3:   /* 清空播放队列 */
                    clearQueue(&playQueue);
                    printf("播放队列已清空！\n");
                    break;

                case 4:   /* 打乱播放队列 */
                    shuffleQueue(&playQueue);
                    break;

                case 0:
                    back = 1;
                    break;

                default:
                    printf("无效的选择，请重新输入！\n");
                    break;
                }
            }
            break;
        }

        case 3:   /* 播放历史查看 */
            displayStack(&playHistory);
            break;

        case 4:   /* 从队列中播放 */
            if (dequeue(&playQueue, &song)) {
                printf("\n正在播放：\n");
                printSongDetail(&song);
                printf("播放完成！\n");
                push(&playHistory, song);   /* 记录到播放历史 */
            }
            break;

        case 5:   /* 随机播放：从歌曲列表随机选一首 */
            if (getRandomSong(songList, &song)) {
                printf("\n随机播放：\n");
                printSongDetail(&song);
                printf("播放完成！\n");
                push(&playHistory, song);
            } else {
                printf("歌曲列表为空，无法随机播放！\n");
            }
            break;

        case 0:   /* 退出程序 */
            printf("感谢使用，再见！\n");
            /* 释放链表 */
            while (songList != NULL) {
                ListNode *temp = songList;
                songList = songList->next;
                free(temp);
            }
            clearQueue(&playQueue);
            clearStack(&playHistory);
            return 0;

        default:
            printf("无效的选择，请重新输入！\n");
            break;
        }
    }

    return 0;
}
