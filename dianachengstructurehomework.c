/*
 * music_player.c —— 基于 C 语言的音乐播放器
 *
 * 数据结构：
 *   - 单链表（歌曲库）
 *   - 链式队列（播放队列，FIFO）
 *   - 链式栈（播放历史，LIFO）
 *
 * 编译（Windows / MinGW）：
 *   gcc music_player.c -o music_player.exe -fexec-charset=GBK
 * 运行：
 *   ./music_player.exe
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---------- 常量 ---------- */
#define MAX_NAME_LEN    64
#define MAX_ARTIST_LEN  64
#define MAX_ALBUM_LEN   64
#define INPUT_BUF_LEN   128
#define MAX_HISTORY     50

/* ---------- 数据结构 ---------- */

/* 歌曲信息 */
typedef struct {
    char name[MAX_NAME_LEN];
    char artist[MAX_ARTIST_LEN];
    char album[MAX_ALBUM_LEN];
} Song;

/* 链表节点：歌曲库 */
typedef struct ListNode {
    Song song;
    struct ListNode *next;
} ListNode;

/* 队列节点与队列：播放队列 */
typedef struct QueueNode {
    Song song;
    struct QueueNode *next;
} QueueNode;

typedef struct {
    QueueNode *front;
    QueueNode *rear;
    int size;
} Queue;

/* 栈节点与栈：播放历史 */
typedef struct StackNode {
    Song song;
    struct StackNode *next;
} StackNode;

typedef struct {
    StackNode *top;
    int size;
} Stack;

/* ---------- 输入辅助 ---------- */

/* 去掉 fgets 读到的行尾换行符 */
static void trimNewline(char *s) {
    if (s == NULL) return;
    s[strcspn(s, "\n")] = '\0';
}

/* 读取一行字符串；返回 1 成功，0 表示 EOF */
static int readLine(char *buf, int size) {
    if (buf == NULL || size <= 0) return 0;
    if (fgets(buf, size, stdin) == NULL) return 0;
    trimNewline(buf);
    return 1;
}

/* 读取一个整数选项；无法解析时返回 -1，避免 scanf 残留脏数据 */
static int readInt(void) {
    char buf[INPUT_BUF_LEN];
    int value = 0;
    if (!readLine(buf, sizeof(buf))) return -1;
    if (sscanf(buf, "%d", &value) != 1) return -1;
    return value;
}

/* ---------- 链表操作（歌曲库） ---------- */

/* 创建链表节点 */
ListNode *createListNode(Song song) {
    ListNode *node = (ListNode *)malloc(sizeof(ListNode));
    if (node == NULL) {
        printf("内存分配失败！\n");
        return NULL;
    }
    node->song = song;
    node->next = NULL;
    return node;
}

/* 在链表末尾添加歌曲 */
void addSongToList(ListNode **head, Song song) {
    ListNode *newNode;
    ListNode *current;

    if (head == NULL) return;

    newNode = createListNode(song);
    if (newNode == NULL) return;

    if (*head == NULL) {
        *head = newNode;
    } else {
        current = *head;
        while (current->next != NULL) {
            current = current->next;
        }
        current->next = newNode;
    }
    printf("歌曲 \"%s\" 添加成功！\n", song.name);
}

/* 根据名称查找歌曲，返回节点指针，未找到返回 NULL */
ListNode *findSongInList(ListNode *head, const char *name) {
    ListNode *current = head;
    if (name == NULL) return NULL;
    while (current != NULL) {
        if (strcmp(current->song.name, name) == 0) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

/* 根据名称删除歌曲：返回 1 成功，0 失败 */
int deleteSongFromList(ListNode **head, const char *name) {
    ListNode *current;
    ListNode *prev = NULL;

    if (head == NULL || name == NULL) return 0;
    if (*head == NULL) {
        printf("歌曲列表为空！\n");
        return 0;
    }

    current = *head;

    /* 删除头节点 */
    if (strcmp(current->song.name, name) == 0) {
        *head = current->next;
        free(current);
        printf("歌曲 \"%s\" 删除成功！\n", name);
        return 1;
    }

    /* 查找目标节点 */
    while (current != NULL && strcmp(current->song.name, name) != 0) {
        prev = current;
        current = current->next;
    }
    if (current == NULL || prev == NULL) {
        printf("未找到歌曲 \"%s\"！\n", name);
        return 0;
    }

    prev->next = current->next;
    free(current);
    printf("歌曲 \"%s\" 删除成功！\n", name);
    return 1;
}

/* 修改歌曲信息：返回 1 成功，0 失败 */
int modifySongInList(ListNode *head, const char *name) {
    ListNode *node = findSongInList(head, name);
    char buf[INPUT_BUF_LEN];

    if (node == NULL) {
        printf("未找到歌曲 \"%s\"！\n", name);
        return 0;
    }

    printf("当前歌曲信息：\n");
    printf("  名称：%s\n", node->song.name);
    printf("  歌手：%s\n", node->song.artist);
    printf("  专辑：%s\n", node->song.album);

    printf("新名称（直接回车保持原值）：");
    if (readLine(buf, sizeof(buf)) && strlen(buf) > 0) {
        strncpy(node->song.name, buf, MAX_NAME_LEN - 1);
        node->song.name[MAX_NAME_LEN - 1] = '\0';
    }

    printf("新歌手（直接回车保持原值）：");
    if (readLine(buf, sizeof(buf)) && strlen(buf) > 0) {
        strncpy(node->song.artist, buf, MAX_ARTIST_LEN - 1);
        node->song.artist[MAX_ARTIST_LEN - 1] = '\0';
    }

    printf("新专辑（直接回车保持原值）：");
    if (readLine(buf, sizeof(buf)) && strlen(buf) > 0) {
        strncpy(node->song.album, buf, MAX_ALBUM_LEN - 1);
        node->song.album[MAX_ALBUM_LEN - 1] = '\0';
    }

    printf("修改成功！\n");
    return 1;
}

/* 显示所有歌曲 */
void displayAllSongs(ListNode *head) {
    int index = 1;
    ListNode *current = head;

    if (head == NULL) {
        printf("歌曲列表为空！\n");
        return;
    }

    printf("\n========== 歌曲列表 ==========\n");
    printf("%-4s %-24s %-18s %-24s\n", "序号", "歌曲名称", "歌手", "专辑");
    printf("------------------------------------------------------------\n");
    for (current = head; current != NULL; current = current->next) {
        printf("%-4d %-24s %-18s %-24s\n",
               index++,
               current->song.name,
               current->song.artist,
               current->song.album);
    }
    printf("================================\n\n");
}

/* 按名称排序（冒泡排序，只交换数据不交换节点） */
void sortSongsByName(ListNode **head) {
    ListNode *ptr1;
    ListNode *lptr = NULL;
    int swapped;

    if (head == NULL || *head == NULL || (*head)->next == NULL) return;

    do {
        swapped = 0;
        ptr1 = *head;
        while (ptr1->next != lptr) {
            if (strcmp(ptr1->song.name, ptr1->next->song.name) > 0) {
                Song temp = ptr1->song;
                ptr1->song = ptr1->next->song;
                ptr1->next->song = temp;
                swapped = 1;
            }
            ptr1 = ptr1->next;
        }
        lptr = ptr1;
    } while (swapped);

    printf("歌曲列表已按名称排序！\n");
}

/* 获取链表长度 */
int getListLength(ListNode *head) {
    int count = 0;
    ListNode *current = head;
    while (current != NULL) {
        count++;
        current = current->next;
    }
    return count;
}

/* 从歌曲库随机取一首；返回 1 成功，0 表示歌曲库为空 */
int getRandomSong(ListNode *head, Song *out) {
    int index;
    int target;
    ListNode *current;

    if (head == NULL || out == NULL) return 0;

    target = rand() % getListLength(head);
    index = 0;
    for (current = head; current != NULL; current = current->next, index++) {
        if (index == target) {
            *out = current->song;
            return 1;
        }
    }
    return 0;
}

/* ---------- 队列操作（播放队列） ---------- */

/* 初始化队列 */
void initQueue(Queue *queue) {
    if (queue == NULL) return;
    queue->front = NULL;
    queue->rear = NULL;
    queue->size = 0;
}

/* 入队 */
void enqueue(Queue *queue, Song song) {
    QueueNode *newNode;

    if (queue == NULL) return;

    newNode = (QueueNode *)malloc(sizeof(QueueNode));
    if (newNode == NULL) {
        printf("内存分配失败！\n");
        return;
    }
    newNode->song = song;
    newNode->next = NULL;

    if (queue->rear == NULL) {
        queue->front = queue->rear = newNode;
    } else {
        queue->rear->next = newNode;
        queue->rear = newNode;
    }
    queue->size++;
    printf("歌曲 \"%s\" 已添加到播放队列！\n", song.name);
}

/* 出队：返回 1 成功，0 队列为空 */
int dequeue(Queue *queue, Song *song) {
    QueueNode *temp;

    if (queue == NULL || song == NULL) return 0;
    if (queue->front == NULL) {
        printf("播放队列为空！\n");
        return 0;
    }

    temp = queue->front;
    *song = temp->song;
    queue->front = queue->front->next;
    if (queue->front == NULL) {
        queue->rear = NULL;
    }
    free(temp);
    queue->size--;
    return 1;
}

/* 显示播放队列 */
void displayQueue(Queue *queue) {
    int index = 1;
    QueueNode *current;

    if (queue == NULL) return;
    if (queue->front == NULL) {
        printf("播放队列为空！\n");
        return;
    }

    printf("\n========== 播放队列 ==========\n");
    printf("%-4s %-24s %-18s %-24s\n", "序号", "歌曲名称", "歌手", "专辑");
    printf("------------------------------------------------------------\n");
    for (current = queue->front; current != NULL; current = current->next) {
        printf("%-4d %-24s %-18s %-24s\n",
               index++,
               current->song.name,
               current->song.artist,
               current->song.album);
    }
    printf("================================\n");
    printf("队列中共有 %d 首歌曲\n\n", queue->size);
}

/* 清空队列 */
void clearQueue(Queue *queue) {
    QueueNode *temp;

    if (queue == NULL) return;
    while (queue->front != NULL) {
        temp = queue->front;
        queue->front = queue->front->next;
        free(temp);
    }
    queue->rear = NULL;
    queue->size = 0;
}

/* 随机打乱播放队列（Fisher-Yates） */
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
    songs = (Song *)malloc((size_t)size * sizeof(Song));
    if (songs == NULL) {
        printf("内存分配失败！\n");
        return;
    }

    current = queue->front;
    for (i = 0; i < size; i++) {
        songs[i] = current->song;
        current = current->next;
    }

    for (i = size - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        temp = songs[i];
        songs[i] = songs[j];
        songs[j] = temp;
    }

    clearQueue(queue);
    for (i = 0; i < size; i++) {
        QueueNode *newNode = (QueueNode *)malloc(sizeof(QueueNode));
        if (newNode == NULL) {
            printf("内存分配失败！\n");
            break;
        }
        newNode->song = songs[i];
        newNode->next = NULL;
        if (queue->rear == NULL) {
            queue->front = queue->rear = newNode;
        } else {
            queue->rear->next = newNode;
            queue->rear = newNode;
        }
        queue->size++;
    }
    free(songs);
    printf("播放队列已随机打乱！\n");
}

/* ---------- 栈操作（播放历史） ---------- */

/* 初始化栈 */
void initStack(Stack *stack) {
    if (stack == NULL) return;
    stack->top = NULL;
    stack->size = 0;
}

/* 入栈：记录播放历史，超过上限时丢弃最旧的记录 */
void push(Stack *stack, Song song) {
    StackNode *newNode;
    StackNode *current;

    if (stack == NULL) return;

    newNode = (StackNode *)malloc(sizeof(StackNode));
    if (newNode == NULL) {
        printf("内存分配失败！\n");
        return;
    }
    newNode->song = song;
    newNode->next = stack->top;
    stack->top = newNode;
    stack->size++;

    /* 历史记录容量限制 */
    if (stack->size > MAX_HISTORY) {
        current = stack->top;
        while (current->next != NULL && current->next->next != NULL) {
            current = current->next;
        }
        if (current->next != NULL) {
            free(current->next);
            current->next = NULL;
            stack->size--;
        }
    }
}

/* 出栈：返回 1 成功，0 栈为空 */
int pop(Stack *stack, Song *song) {
    StackNode *temp;

    if (stack == NULL || song == NULL) return 0;
    if (stack->top == NULL) {
        printf("播放历史为空！\n");
        return 0;
    }

    temp = stack->top;
    *song = temp->song;
    stack->top = stack->top->next;
    free(temp);
    stack->size--;
    return 1;
}

/* 显示播放历史（不删除元素） */
void displayStack(Stack *stack) {
    int index = 1;
    StackNode *current;

    if (stack == NULL) return;
    if (stack->top == NULL) {
        printf("播放历史为空！\n");
        return;
    }

    printf("\n========== 播放历史 ==========\n");
    printf("%-4s %-24s %-18s %-24s\n", "序号", "歌曲名称", "歌手", "专辑");
    printf("------------------------------------------------------------\n");
    for (current = stack->top; current != NULL; current = current->next) {
        printf("%-4d %-24s %-18s %-24s\n",
               index++,
               current->song.name,
               current->song.artist,
               current->song.album);
    }
    printf("================================\n");
    printf("历史记录中共有 %d 首歌曲\n\n", stack->size);
}

/* 清空栈 */
void clearStack(Stack *stack) {
    StackNode *temp;

    if (stack == NULL) return;
    while (stack->top != NULL) {
        temp = stack->top;
        stack->top = stack->top->next;
        free(temp);
    }
    stack->size = 0;
}

/* ---------- 辅助功能 ---------- */

/* 输入歌曲信息 */
Song inputSong(void) {
    Song song;
    char buf[INPUT_BUF_LEN];

    memset(&song, 0, sizeof(song));

    printf("请输入歌曲名称：");
    if (readLine(buf, sizeof(buf))) {
        strncpy(song.name, buf, MAX_NAME_LEN - 1);
    }

    printf("请输入歌手：");
    if (readLine(buf, sizeof(buf))) {
        strncpy(song.artist, buf, MAX_ARTIST_LEN - 1);
    }

    printf("请输入专辑：");
    if (readLine(buf, sizeof(buf))) {
        strncpy(song.album, buf, MAX_ALBUM_LEN - 1);
    }

    return song;
}

/* 播放一首歌：打印信息并压入播放历史 */
void playSong(Stack *history, Song song) {
    printf("\n正在播放：\n");
    printf("  名称：%s\n", song.name);
    printf("  歌手：%s\n", song.artist);
    printf("  专辑：%s\n", song.album);
    printf("播放完成！\n");
    push(history, song);
}

/* ---------- 菜单 ---------- */

void showMainMenu(void) {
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

void showSongMenu(void) {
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

void showQueueMenu(void) {
    printf("\n========== 播放队列管理 ==========\n");
    printf("1. 添加歌曲到播放队列\n");
    printf("2. 显示播放队列\n");
    printf("3. 清空播放队列\n");
    printf("4. 随机打乱播放队列\n");
    printf("0. 返回主菜单\n");
    printf("================================\n");
    printf("请选择操作：");
}

/* ---------- 子菜单处理 ---------- */

static void songMenu(ListNode **songList) {
    int subChoice;
    char name[INPUT_BUF_LEN];

    while (1) {
        showSongMenu();
        subChoice = readInt();
        if (subChoice == 0) return;

        switch (subChoice) {
        case 1:
            addSongToList(songList, inputSong());
            break;
        case 2:
            printf("请输入要删除的歌曲名称：");
            if (readLine(name, sizeof(name))) deleteSongFromList(songList, name);
            break;
        case 3:
            printf("请输入要修改的歌曲名称：");
            if (readLine(name, sizeof(name))) modifySongInList(*songList, name);
            break;
        case 4: {
            ListNode *found;
            printf("请输入要查询的歌曲名称：");
            if (!readLine(name, sizeof(name))) break;
            found = findSongInList(*songList, name);
            if (found != NULL) {
                printf("\n找到歌曲：\n");
                printf("  名称：%s\n", found->song.name);
                printf("  歌手：%s\n", found->song.artist);
                printf("  专辑：%s\n", found->song.album);
            } else {
                printf("未找到歌曲 \"%s\"！\n", name);
            }
            break;
        }
        case 5:
            displayAllSongs(*songList);
            break;
        case 6:
            sortSongsByName(songList);
            break;
        default:
            printf("无效的选择，请重新输入！\n");
        }
    }
}

static void queueMenu(Queue *playQueue, ListNode *songList) {
    int subChoice;
    char name[INPUT_BUF_LEN];

    while (1) {
        showQueueMenu();
        subChoice = readInt();
        if (subChoice == 0) return;

        switch (subChoice) {
        case 1: {
            ListNode *found;
            printf("请输入要添加到播放队列的歌曲名称：");
            if (!readLine(name, sizeof(name))) break;
            found = findSongInList(songList, name);
            if (found != NULL) {
                enqueue(playQueue, found->song);
            } else {
                printf("未找到歌曲 \"%s\"！请先在歌曲管理中添加该歌曲。\n", name);
            }
            break;
        }
        case 2:
            displayQueue(playQueue);
            break;
        case 3:
            clearQueue(playQueue);
            printf("播放队列已清空！\n");
            break;
        case 4:
            shuffleQueue(playQueue);
            break;
        default:
            printf("无效的选择，请重新输入！\n");
        }
    }
}

/* ---------- 主程序 ---------- */

int main(void) {
    ListNode *songList = NULL; /* 歌曲列表（链表） */
    Queue playQueue;           /* 播放队列 */
    Stack playHistory;         /* 播放历史 */
    Song song;
    int choice;

    initQueue(&playQueue);
    initStack(&playHistory);
    srand((unsigned int)time(NULL));

    printf("欢迎使用音乐播放器！\n");

    while (1) {
        showMainMenu();
        choice = readInt();

        switch (choice) {
        case 1:
            songMenu(&songList);
            break;

        case 2:
            queueMenu(&playQueue, songList);
            break;

        case 3:
            displayStack(&playHistory);
            break;

        case 4: /* 从队列播放 */
            if (dequeue(&playQueue, &song)) {
                playSong(&playHistory, song);
            }
            break;

        case 5: /* 从歌曲库随机播放 */
            if (getRandomSong(songList, &song)) {
                playSong(&playHistory, song);
            } else {
                printf("歌曲列表为空！\n");
            }
            break;

        case 0: { /* 退出：释放全部内存 */
            ListNode *tempNode;
            printf("感谢使用，再见！\n");
            while (songList != NULL) {
                tempNode = songList;
                songList = songList->next;
                free(tempNode);
            }
            clearQueue(&playQueue);
            clearStack(&playHistory);
            return 0;
        }

        default:
            printf("无效的选择，请重新输入！\n");
        }
    }
}
