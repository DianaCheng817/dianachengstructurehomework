/*
 * dianachengstructurehomework.c
 * 音乐播放器（C 版）—— 按《C版本-音乐播放器实现步骤》分阶段实现
 *
 * 当前进度：第 1、2 阶段 + 第 3 阶段（3.1 ~ 3.6） + 第 4 阶段（4.1 ~ 4.5） + 第 5 阶段（5.1 ~ 5.5） + 第 6 阶段（6.1 ~ 6.3）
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

/* ===================== 阶段自测 main =====================
 * 文档要求：每写完一段就编译测试。
 * 这里验证 3.1 ~ 3.6、4.1 ~ 4.5、6.1 ~ 6.3。
 * 该自测 main 在第 8 阶段整合时会被正式主程序替换。
 */
int main(void) {
    ListNode *songList = NULL; /* 歌曲列表（链表）头指针 */
    ListNode *found;           /* 查找结果 */
    ListNode *current;
    ListNode *temp;
    Queue playQueue;           /* 播放队列 */
    Stack playHistory;         /* 播放历史（两个队列模拟的栈） */
    int index;
    int i;
    Song song;

    /* ---------- 初始化随机数种子（6.3 随机播放前必须做） ---------- */
    srand((unsigned int)time(NULL));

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

    /* ---------- 测试 3.5：显示所有歌曲（表格对齐） ---------- */
    printf("\n---------- 测试 3.5：显示所有歌曲 ----------\n");
    displayAllSongs(songList);

    /* ---------- 测试 3.5：空链表也不该崩 ---------- */
    displayAllSongs(NULL);

    /* ---------- 测试 3.7：按名称排序 ---------- */
    printf("\n---------- 测试 3.7：按名称升序排序 ----------\n");
    printf("排序前顺序：");
    for (current = songList; current != NULL; current = current->next) {
        printf("%s ", current->song.name);
    }
    printf("\n");

    sortSongsByName(songList);

    printf("排序后顺序：");
    for (current = songList; current != NULL; current = current->next) {
        printf("%s ", current->song.name);
    }
    printf("\n");

    /* 边界：空表不该崩 */
    sortSongsByName(NULL);
    /* 边界：单节点天然有序，直接放它进去也不该出错 */
    if (songList != NULL) {
        ListNode *single = createListNode(songList->song);
        sortSongsByName(single);
        free(single);
    }

    /* ---------- 测试 3.6：修改歌曲信息 ---------- */
    printf("---------- 测试 3.6：修改 \"七里香\" ----------\n");
    printf("说明：接下来三行直接回车=保持原值，输入新内容=改写\n\n");
    modifySongInList(songList, "七里香");

    /* 改完再显示一次，确认三项都被改写 */
    displayAllSongs(songList);

    /* ---------- 测试 3.6：修改不存在的歌 ---------- */
    modifySongInList(songList, "不存在的歌");

    /* ---------- 测试 4.1：初始化队列 ---------- */
    printf("\n---------- 测试 4.1 ~ 4.5：播放队列 ----------\n");
    initQueue(&playQueue);
    printf("队列初始化后：front=%s, rear=%s, size=%d\n",
           playQueue.front == NULL ? "NULL" : "非空",
           playQueue.rear == NULL ? "NULL" : "非空",
           playQueue.size);

    /* ---------- 测试 4.2：入队（把三首歌依次放进播放队列） ---------- */
    for (current = songList; current != NULL; current = current->next) {
        enqueue(&playQueue, current->song);
    }

    /* ---------- 测试 4.4：显示播放队列 ---------- */
    displayQueue(&playQueue);

    /* ---------- 测试 4.3：出队（播放下一首） ---------- */
    if (dequeue(&playQueue, &song)) {
        printf("出队播放：%s / %s / %s\n", song.name, song.artist, song.album);
    }
    if (dequeue(&playQueue, &song)) {
        printf("出队播放：%s / %s / %s\n", song.name, song.artist, song.album);
    }
    printf("出队两次后：");
    displayQueue(&playQueue);

    /* ---------- 测试 4.5：清空队列 ---------- */
    clearQueue(&playQueue);
    printf("清空后：front=%s, rear=%s, size=%d\n",
           playQueue.front == NULL ? "NULL" : "非空",
           playQueue.rear == NULL ? "NULL" : "非空",
           playQueue.size);

    /* ---------- 测试 4.3 边界：空队列出队 ---------- */
    if (!dequeue(&playQueue, &song)) {
        printf("空队列出队：返回 0，符合预期\n");
    }

    /* ---------- 测试 6.2：链表长度 ---------- */
    printf("\n---------- 测试 6.1 ~ 6.3 ----------\n");
    printf("歌曲列表长度：%d\n", getListLength(songList));

    /* ---------- 测试 6.3.1：从歌曲列表随机播放 5 次 ---------- */
    printf("随机播放 5 次：\n");
    for (i = 0; i < 5; i++) {
        if (getRandomSong(songList, &song)) {
            printf("  第 %d 次：%s\n", i + 1, song.name);
        }
    }

    /* ---------- 测试 6.3.1 边界：空链表随机播放 ---------- */
    printf("空链表随机播放：%s\n",
           getRandomSong(NULL, &song) == 0 ? "返回 0，符合预期" : "异常");

    /* ---------- 测试 6.3.2：打乱播放队列 ---------- */
    for (current = songList; current != NULL; current = current->next) {
        enqueue(&playQueue, current->song);
    }
    printf("\n打乱前：");
    displayQueue(&playQueue);
    shuffleQueue(&playQueue);
    printf("打乱后：");
    displayQueue(&playQueue);

    /* ---------- 测试 5.1 ~ 5.5：两个队列模拟栈 ---------- */
    printf("\n---------- 测试 5.1 ~ 5.5：播放历史（两队列模拟栈） ----------\n");
    initStack(&playHistory);
    printf("初始化后：in.size=%d, tmp.size=%d, size=%d\n",
           playHistory.in.size, playHistory.tmp.size, playHistory.size);

    /* 依次“播放”三首歌：晴天 → 七里香 → 夜曲 */
    for (current = songList; current != NULL; current = current->next) {
        push(&playHistory, current->song);
        printf("记录播放：%s\n", current->song.name);
    }
    displayStack(&playHistory);

    /* 取栈顶但不弹出，应仍是最后压入的“夜曲” */
    if (peekStack(&playHistory, &song)) {
        printf("peekStack 取到：%s（应为最后压入的），size 仍为 %d\n",
               song.name, playHistory.size);
    }

    /* 连续出栈，验证 LIFO */
    while (pop(&playHistory, &song)) {
        printf("pop 弹出：%s\n", song.name);
    }
    printf("全部弹出后：size=%d，两队列都应为空\n", playHistory.size);

    /* 边界：空栈出栈 */
    if (!pop(&playHistory, &song)) {
        printf("空栈出栈：返回 0，符合预期\n");
    }

    /* 再压两首，测 clearStack */
    if (songList != NULL) push(&playHistory, songList->song);
    if (songList != NULL && songList->next != NULL) push(&playHistory, songList->next->song);
    clearStack(&playHistory);
    printf("清空后：in.size=%d, tmp.size=%d, size=%d\n",
           playHistory.in.size, playHistory.tmp.size, playHistory.size);

    /* ---------- 测试 6.1：键盘输入歌曲信息 ---------- */
    printf("请输入一首新歌（测试 6.1，输入内容会加入列表）：\n");
    song = inputSong();
    printf("读到的歌曲：%s / %s / %s\n", song.name, song.artist, song.album);
    addSongToList(&songList, song);

    clearQueue(&playQueue);

    /* ---------- 测试 3.4：删除列表中的某个节点 ---------- */
    printf("\n---------- 测试 3.4：删除 ----------\n");
    deleteSongFromList(&songList, "晴天");
    printf("删除 \"晴天\" 后链表首元素：%s\n",
           songList == NULL ? "空" : songList->song.name);

    /* ---------- 测试 3.4：删除中间节点 ---------- */
    deleteSongFromList(&songList, "七里香");

    /* ---------- 测试 3.4：删除不存在的歌（剩 夜曲） ---------- */
    deleteSongFromList(&songList, "晴天");

    /* ---------- 测试 3.4：删除尾节点 ---------- */
    deleteSongFromList(&songList, "夜曲");

    /* 3.6 的改名测试把“晴天”改成了别的名字，可能还留有一条，这里一并删掉 */
    while (songList != NULL) {
        char lastName[MAX_NAME_LEN];
        strncpy(lastName, songList->song.name, MAX_NAME_LEN - 1);
        lastName[MAX_NAME_LEN - 1] = '\0';
        deleteSongFromList(&songList, lastName);
    }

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

    printf("\n第 1 ~ 6 阶段（至 6.3）测试完成，内存已释放。\n");

    return 0;
}
