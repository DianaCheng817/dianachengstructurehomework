/*
 * comment_system.c
 * 模拟抖音评论系统 —— 按《模拟抖音评论系统实现》分阶段实现
 * 数据结构：多叉树（每个评论节点可以有任意多个子回复）
 *
 * 当前进度：第一 ~ 九阶段全部完成（建树、遍历、查找、删除、统计、菜单、主循环）
 *   2.1 CommentNode    评论节点（多叉树节点）
 *   2.2 CommentSystem  评论系统（森林：多个主评论构成的树集合）
 *   3.1 createCommentNode  创建评论节点
 *   3.2 addReply           添加回复（realloc 扩容 + 深度限制）
 *   3.3 initCommentSystem / addRootComment  初始化系统与添加主评论
 *   4.1 displayComment     前序遍历显示一棵评论树（带缩进）
 *   4.2 postOrderTraverse  后序遍历（用函数指针，供释放/统计复用）
 *   4.3 displayAllComments 显示整个森林
 *   5.1 findCommentById / findCommentInSystem  按 ID 查找
 *   5.2 findCommentsByAuthor  按作者收集评论
 *   6.1 removeFromParent  从父节点摘除子节点
 *   6.2 deleteComment     级联删除（含全部子回复）
 *   6.3 deleteCommentFromSystem  从系统中按 ID 删除
 *   7.1 countAllComments / countTotalComments  评论计数
 *   7.2 getTreeDepth      计算树最大深度
 *   7.3 likeComment       点赞
 *   7.4 inputCommentInfo  键盘输入评论信息
 *   8.1 showMainMenu / 8.2 showSearchMenu  菜单
 *   9   main 主循环整合
 *
 * 阶段规划：
 *   第一阶段  项目基础搭建 —— 源文件、头文件、常量宏
 *   第二阶段  数据结构定义 —— CommentNode、CommentSystem
 *   第三阶段  树的基本操作 —— 创建节点(3.1)、添加回复(3.2)、初始化系统与添加主评论(3.3)
 *   第四阶段  树的遍历     —— 前序显示、后序删除、显示全部
 *   第五阶段  查找操作     —— 按 ID、按作者
 *   第六阶段  删除操作     —— 从父节点摘除、级联删除
 *   第七阶段  统计与辅助   —— 计数、深度、点赞、输入
 *   第八阶段  菜单系统
 *   第九阶段  主程序整合
 *   第十阶段  测试与调试
 *
 * 编译（Windows + MinGW，源码为 UTF-8，运行时转 GBK 显示）：
 *   gcc comment_system.c -o comment_system.exe -fexec-charset=GBK -Wall
 * 若用 Code::Blocks 自带 MinGW（gcc 4.9.2），需额外指定汇编器目录：
 *   gcc -B "C:/Program Files (x86)/CodeBlocks/MinGW/bin/" comment_system.c -o comment_system.exe -fexec-charset=GBK -Wall
 * 运行：./comment_system.exe
 */

/* ===================== 1.2 头文件 ===================== */
#include <stdio.h>   /* 输入输出：printf、scanf、fgets */
#include <stdlib.h>  /* 动态内存：malloc、realloc、free */
#include <string.h>  /* 字符串：strcpy、strcmp、strlen、strcspn */
#include <time.h>    /* 时间戳：time */

/* ===================== 1.3 常量宏 =====================
 * 用宏而不是散落的“魔鬼数字”，改限制只要改这里。
 * 注意：字符串字段用 fgets(buf, SIZE, stdin) 读取，最多存 SIZE-1 字节，
 *       一个汉字 GBK 占 2 字节、UTF-8 占 3 字节，所以：
 *       MAX_AUTHOR_LEN 64  → 约 21 个汉字
 *       MAX_CONTENT_LEN 512 → 约 170 个汉字，够一条正常评论用。
 */
#define MAX_CONTENT_LEN         512   /* 评论内容最大长度（含结尾 '\0'） */
#define MAX_AUTHOR_LEN          64    /* 作者名称最大长度（含结尾 '\0'） */
#define MAX_DEPTH               3     /* 最大嵌套深度：0=主评论，1/2/3=回复层数 */
#define INIT_CHILDREN_CAPACITY  4     /* 子节点数组的初始容量 */

/* ===================== 2.1 评论节点（多叉树节点） =====================
 * 每个节点就是一条评论，回复挂在 children 数组里，形成“一对多”的树形结构。
 * children 用“指针数组 + 容量”的方式动态增长，既支持任意多个回复，
 * 又不用像链表那样为每个孩子多存一个 next 指针。
 */
typedef struct CommentNode {
    /* ---- 数据部分 ---- */
    int id;                            /* 评论ID（系统内唯一） */
    char content[MAX_CONTENT_LEN];     /* 评论内容 */
    char author[MAX_AUTHOR_LEN];       /* 作者名称 */
    time_t timestamp;                  /* 发布时间戳 */
    int likeCount;                     /* 点赞数 */

    /* ---- 树结构部分 ---- */
    struct CommentNode *parent;        /* 父节点，NULL 表示这是主评论 */
    struct CommentNode **children;     /* 子节点指针数组（动态分配） */
    int childCount;                    /* 当前子节点数量 */
    int childCapacity;                 /* 子节点数组当前容量 */
    int depth;                         /* 嵌套深度：0=主评论 */
} CommentNode;

/* ===================== 2.2 评论系统（森林） =====================
 * 整个系统由多棵评论树组成：rootComments 里每个元素都是一棵树的根（主评论）。
 * nextId 负责发号，保证 ID 唯一且不复用。
 */
typedef struct {
    CommentNode **rootComments;   /* 主评论指针数组（森林） */
    int rootCount;                /* 当前主评论数量 */
    int rootCapacity;             /* 主评论数组容量 */
    int nextId;                   /* 下一个可用的评论ID */
} CommentSystem;

/* 第七阶段统计函数的前置声明（定义在 7.1，先于 4.3 的显示函数使用） */
int countAllComments(CommentNode *root);
int countTotalComments(CommentSystem *system);

/* ===================== 3.1 创建评论节点 =====================
 * 功能：按给定内容造一个“孤立”的评论节点（不挂到任何父节点上）
 * 入参：id —— 评论编号；content —— 评论内容；author —— 作者名
 * 返回：新节点指针；内存不足返回 NULL
 * 改进点：
 *   1) 原文档用 strcpy 直接拷贝，输入超过缓冲区就会越界写；这里改用
 *      strncpy + 手动补 '\0'，宁可截断也不溢出；
 *   2) content/author 加 const，明确函数只是读这两段字符串；
 *   3) 入参为 NULL 时直接拒绝，避免 strncpy 解引用空指针。
 */
CommentNode *createCommentNode(int id, const char *content, const char *author) {
    CommentNode *node;

    /* 入参校验：内容或作者为空都视为非法，交给调用方处理 */
    if (content == NULL || author == NULL) {
        printf("创建评论失败：内容或作者为空！\n");
        return NULL;
    }

    node = (CommentNode *)malloc(sizeof(CommentNode));
    if (node == NULL) {
        printf("创建评论失败：内存分配失败！\n");
        return NULL;
    }

    /* ---- 数据部分 ---- */
    node->id = id;

    strncpy(node->content, content, MAX_CONTENT_LEN - 1);
    node->content[MAX_CONTENT_LEN - 1] = '\0';   /* 保证以 '\0' 结尾 */

    strncpy(node->author, author, MAX_AUTHOR_LEN - 1);
    node->author[MAX_AUTHOR_LEN - 1] = '\0';

    node->timestamp = time(NULL);
    node->likeCount = 0;

    /* ---- 树结构部分：新节点是孤立的，等 addReply / addRootComment 再挂接 ---- */
    node->parent = NULL;
    node->children = NULL;
    node->childCount = 0;
    node->childCapacity = 0;
    node->depth = 0;

    return node;
}

/* ===================== 3.2 添加回复（建立父子关系） =====================
 * 功能：把 reply 挂到 parent 的 children 数组末尾，并更新它的深度
 * 入参：parent —— 父评论；reply —— 要挂上去的回复节点
 * 返回：1 成功；0 达到深度上限、内存不足或入参非法
 * 改进点：
 *   1) 原文档没做空指针校验，parent 为 NULL 时会直接崩；
 *   2) realloc 的返回值先存到临时指针再赋值——直接写回 parent->children
 *      会在失败时丢掉原数组，造成内存泄漏（这是教材里常见的错误写法）；
 *   3) 同一节点不能被重复挂载（已 mount 过的节点再挂会让树结构错乱）。
 */
int addReply(CommentNode *parent, CommentNode *reply) {
    CommentNode **newChildren;
    int newCapacity;

    if (parent == NULL || reply == NULL) {
        printf("添加回复失败：父评论或回复为空！\n");
        return 0;
    }

    /* 边界：深度限制。parent->depth 已是 0..MAX_DEPTH，再挂一层就超了 */
    if (parent->depth >= MAX_DEPTH) {
        printf("超过最大嵌套深度（%d 层）！无法添加回复。\n", MAX_DEPTH);
        return 0;
    }

    /* 容量不够就按 2 倍扩容（首次用 INIT_CHILDREN_CAPACITY） */
    if (parent->childCount >= parent->childCapacity) {
        newCapacity = (parent->childCapacity == 0)
                          ? INIT_CHILDREN_CAPACITY
                          : parent->childCapacity * 2;

        newChildren = (CommentNode **)realloc(
            parent->children,
            (size_t)newCapacity * sizeof(CommentNode *));

        if (newChildren == NULL) {
            /* 注意：这里 childCapacity 不能改，原数组依然有效 */
            printf("添加回复失败：内存扩展失败！\n");
            return 0;
        }

        parent->children = newChildren;
        parent->childCapacity = newCapacity;
    }

    /* 真正建立父子关系 */
    parent->children[parent->childCount] = reply;
    reply->parent = parent;
    reply->depth = parent->depth + 1;
    parent->childCount++;

    printf("回复添加成功！（父评论 ID=%d，回复 ID=%d，深度=%d）\n",
           parent->id, reply->id, reply->depth);
    return 1;
}

/* ===================== 3.3 初始化评论系统 =====================
 * 功能：把系统置为空森林，ID 从 1 开始发号
 * 入参：system —— 评论系统指针
 * 返回：无
 */
void initCommentSystem(CommentSystem *system) {
    if (system == NULL) return;

    system->rootComments = NULL;
    system->rootCount = 0;
    system->rootCapacity = 0;
    system->nextId = 1;
}

/* ===================== 3.3 添加主评论 =====================
 * 功能：把 comment 追加到系统的主评论数组末尾（成为一棵新树的根）
 * 入参：system —— 评论系统；comment —— 主评论节点
 * 返回：1 成功；0 内存不足或入参非法
 * 改进点：原文成功提示写成了 "Add repley success！"（拼写错误 + 中英混杂），
 *         这里统一成中文提示，并且补了空指针校验。
 */
int addRootComment(CommentSystem *system, CommentNode *comment) {
    CommentNode **newRoots;
    int newCapacity;

    if (system == NULL || comment == NULL) {
        printf("添加主评论失败：系统或评论为空！\n");
        return 0;
    }

    /* 容量不够就按 2 倍扩容 */
    if (system->rootCount >= system->rootCapacity) {
        newCapacity = (system->rootCapacity == 0)
                          ? INIT_CHILDREN_CAPACITY
                          : system->rootCapacity * 2;

        newRoots = (CommentNode **)realloc(
            system->rootComments,
            (size_t)newCapacity * sizeof(CommentNode *));

        if (newRoots == NULL) {
            printf("添加主评论失败：内存扩展失败！\n");
            return 0;
        }

        system->rootComments = newRoots;
        system->rootCapacity = newCapacity;
    }

    /* 主评论必须是“无父、深度 0”，防止调用方误把回复节点当主评论塞进来 */
    comment->parent = NULL;
    comment->depth = 0;

    system->rootComments[system->rootCount] = comment;
    system->rootCount++;

    printf("主评论添加成功！（ID=%d，作者=%s，当前共 %d 条主评论）\n",
           comment->id, comment->author, system->rootCount);
    return 1;
}

/* ===================== 4.1 前序遍历：显示一棵评论树 =====================
 * 功能：先打印当前评论，再递归打印它的所有回复（每深一层多缩进两格）
 * 入参：node —— 子树根节点；indent —— 当前缩进层级（0 表示主评论）
 * 返回：无
 * 改进点：原文档只有一句 printf，看不出层次；这里加了树形连接符 "└"，
 *         并在每行带上 ID / 点赞数，方便对照文档里的示例输出。
 * 注意：indent 应当等于 node->depth（addReply 会自动维护 depth），
 *       两者不一致说明树结构被手工改过，属于 bug 信号。
 */
void displayComment(CommentNode *node, int indent) {
    int i;

    if (node == NULL) return;

    /* 递归保护：正常不会超过 MAX_DEPTH，超了说明树已损坏，直接停手 */
    if (indent > MAX_DEPTH) {
        printf("%*s（缩进超过最大深度，停止显示）\n", indent * 2, "");
        return;
    }

    /* 打印缩进 + 连接符 */
    printf("%*s", indent * 2, "");          /* 每层缩进 2 个空格 */
    if (indent > 0) {
        printf("└ ");
    }

    printf("[%s] %s（ID=%d，点赞=%d）\n",
           node->author, node->content, node->id, node->likeCount);

    /* 递归显示所有子评论（前序：先自己，再孩子） */
    for (i = 0; i < node->childCount; i++) {
        displayComment(node->children[i], indent + 1);
    }
}

/* ===================== 4.2 后序遍历 =====================
 * 功能：先递归处理所有子节点，最后处理当前节点
 * 入参：node —— 子树根；visit —— 访问函数（函数指针，可复用做不同事）
 * 返回：无
 * 为什么要后序：释放内存时必须“先孩子后父亲”，否则父节点一释放，
 *              就再也找不到孩子们了。
 */
void postOrderTraverse(CommentNode *node, void (*visit)(CommentNode *)) {
    int i;

    if (node == NULL || visit == NULL) return;

    /* 先处理所有子节点 */
    for (i = 0; i < node->childCount; i++) {
        postOrderTraverse(node->children[i], visit);
    }

    /* 再处理当前节点 */
    visit(node);
}

/* ===================== 4.3 显示所有评论 =====================
 * 功能：遍历整个森林，把每条主评论及其回复按树形打印出来
 * 入参：system —— 评论系统
 * 返回：无
 * 改进点：原文只判断 rootCount==0；这里额外处理 system 为 NULL 的情况，
 *         并在末尾打印统计，方便测试时一眼看出总条数对不对。
 */
void displayAllComments(CommentSystem *system) {
    int i;

    if (system == NULL) {
        printf("评论系统不存在！\n");
        return;
    }

    if (system->rootCount == 0) {
        printf("\n（暂无评论）\n");
        return;
    }

    printf("\n============== 评论列表 ==============\n");
    for (i = 0; i < system->rootCount; i++) {
        printf("\n--- 主评论 %d ---\n", i + 1);
        displayComment(system->rootComments[i], 0);
    }
    printf("\n--------------------------------------\n");
    printf("共 %d 条主评论，%d 条评论（含回复）\n",
           system->rootCount, countTotalComments(system));
    printf("======================================\n\n");
}

/* ===================== 输入辅助（避免 scanf / fgets 混用残留换行） ===================== */
/* 读一行到 buf，去掉结尾 \r \n；读到 EOF 时置为空串 */
static void readLine(char *buf, int size) {
    if (buf == NULL || size <= 0) return;

    if (fgets(buf, size, stdin) != NULL) {
        buf[strcspn(buf, "\r\n")] = '\0';
    } else {
        buf[0] = '\0';
    }
}

/* 读一个整数选项；非数字输入返回 -1，交给主循环按无效选择处理 */
static int readInt(void) {
    char buf[64];
    int n;

    readLine(buf, sizeof(buf));
    if (sscanf(buf, "%d", &n) != 1) {
        return -1;
    }
    return n;
}

/* ===================== 5.1 按 ID 深度优先查找（单棵子树） =====================
 * 功能：在以 root 为根的子树里按评论 ID 查找节点（DFS 前序）
 * 入参：root —— 子树根；id —— 目标评论 ID
 * 返回：命中节点指针；未命中 / 入参为空返回 NULL
 */
CommentNode *findCommentById(CommentNode *root, int id) {
    int i;

    if (root == NULL) return NULL;

    /* 当前节点匹配，直接返回 */
    if (root->id == id) {
        return root;
    }

    /* 递归查找各子树 */
    for (i = 0; i < root->childCount; i++) {
        CommentNode *found = findCommentById(root->children[i], id);
        if (found != NULL) {
            return found;
        }
    }

    return NULL;
}

/* ===================== 5.1 在整个系统（森林）中按 ID 查找 =====================
 * 功能：遍历所有主评论树，调用 findCommentById 查找目标 ID
 * 入参：system —— 评论系统；id —— 目标评论 ID
 * 返回：命中节点指针；未命中 / 入参为空返回 NULL
 */
CommentNode *findCommentInSystem(CommentSystem *system, int id) {
    int i;

    if (system == NULL) return NULL;

    for (i = 0; i < system->rootCount; i++) {
        CommentNode *found = findCommentById(system->rootComments[i], id);
        if (found != NULL) {
            return found;
        }
    }

    return NULL;
}

/* ===================== 5.2 按作者收集评论 =====================
 * 功能：在以 root 为根的子树里，把作者匹配的节点收集到 results 数组
 * 入参：root —— 子树根；author —— 目标作者；results —— 结果数组；
 *       count —— 已收集数量（入出参）；maxResults —— 结果数组容量
 * 改进点：原文档 author 形参未加 const，这里改为 const char *，明确只读；
 *         并补了 results / count 为空指针时的保护。
 */
void findCommentsByAuthor(CommentNode *root, const char *author,
                          CommentNode **results, int *count, int maxResults) {
    int i;

    if (root == NULL || author == NULL || results == NULL ||
        count == NULL || *count >= maxResults) {
        return;
    }

    /* 当前节点作者匹配，收入结果数组 */
    if (strcmp(root->author, author) == 0) {
        results[*count] = root;
        (*count)++;
    }

    /* 递归收集子树 */
    for (i = 0; i < root->childCount; i++) {
        findCommentsByAuthor(root->children[i], author, results, count, maxResults);
    }
}

/* ===================== 6.1 从父节点子节点数组中摘除指定子节点 =====================
 * 功能：在 parent 的 children 数组里找到 child，后面元素前移，子节点数减一
 * 入参：parent —— 父节点；child —— 要摘除的子节点
 * 说明：只摘指针，不释放 child（释放由 deleteComment 统一负责）
 */
void removeFromParent(CommentNode *parent, CommentNode *child) {
    int index = -1;
    int i;

    if (parent == NULL || child == NULL) return;

    /* 定位 child 在数组中的下标（按指针比较） */
    for (i = 0; i < parent->childCount; i++) {
        if (parent->children[i] == child) {
            index = i;
            break;
        }
    }

    if (index == -1) {
        printf("未找到子节点！\n");
        return;
    }

    /* 后面元素依次前移一位 */
    for (i = index; i < parent->childCount - 1; i++) {
        parent->children[i] = parent->children[i + 1];
    }

    parent->childCount--;
    parent->children[parent->childCount] = NULL;   /* 清掉末尾悬空指针 */
}

/* ===================== 6.2 级联删除评论（含所有子回复） =====================
 * 功能：先递归删除全部子回复（后序），再从父节点摘除并释放本节点
 * 入参：node —— 要删除的评论节点
 * 改进点：原文档释放 children 数组前未置空指针，这里释放后置空，避免二次使用；
 *         递归删除子节点时从后往前，避免下标错乱。
 */
void deleteComment(CommentNode *node) {
    int i;

    if (node == NULL) return;

    /* 先删除所有子评论（后序：先孩子后父亲） */
    for (i = node->childCount - 1; i >= 0; i--) {
        deleteComment(node->children[i]);
    }

    /* 从父节点的子节点数组中摘除自己 */
    if (node->parent != NULL) {
        removeFromParent(node->parent, node);
    }

    /* 释放子节点指针数组，再释放节点本身 */
    if (node->children != NULL) {
        free(node->children);
        node->children = NULL;
    }
    free(node);
}

/* ===================== 6.3 从系统中删除指定 ID 的评论 =====================
 * 功能：按 ID 找到评论；主评论先从系统根数组摘除，再交给 deleteComment 级联释放
 * 入参：system —— 评论系统；id —— 要删除的评论 ID
 * 返回：1 删除成功；0 未找到评论或入参非法
 */
int deleteCommentFromSystem(CommentSystem *system, int id) {
    CommentNode *target;
    int i;

    if (system == NULL) return 0;

    target = findCommentInSystem(system, id);
    if (target == NULL) {
        printf("未找到 ID 为 %d 的评论！\n", id);
        return 0;
    }

    /* 主评论：从系统根数组中摘除 */
    if (target->parent == NULL) {
        for (i = 0; i < system->rootCount; i++) {
            if (system->rootComments[i] == target) {
                int j;
                for (j = i; j < system->rootCount - 1; j++) {
                    system->rootComments[j] = system->rootComments[j + 1];
                }
                system->rootCount--;
                system->rootComments[system->rootCount] = NULL;
                break;
            }
        }
    }

    /* 级联删除评论及其全部回复 */
    deleteComment(target);

    printf("评论 %d 及其所有回复已删除！\n", id);
    return 1;
}

/* ===================== 7.1 统计一棵子树的节点总数 =====================
 * 功能：1（当前节点）+ 各子树节点数之和
 * 入参：root —— 子树根
 * 返回：节点总数；root 为 NULL 返回 0
 */
int countAllComments(CommentNode *root) {
    int count = 1;
    int i;

    if (root == NULL) return 0;

    for (i = 0; i < root->childCount; i++) {
        count += countAllComments(root->children[i]);
    }

    return count;
}

/* ===================== 7.1 统计整个系统的评论总数 =====================
 * 功能：把每棵主评论树的节点数累加
 * 入参：system —— 评论系统
 * 返回：评论总数；system 为 NULL 返回 0
 */
int countTotalComments(CommentSystem *system) {
    int total = 0;
    int i;

    if (system == NULL) return 0;

    for (i = 0; i < system->rootCount; i++) {
        total += countAllComments(system->rootComments[i]);
    }

    return total;
}

/* ===================== 7.2 计算一棵子树的最大深度 =====================
 * 功能：叶子节点深度为 1，向上逐层累加
 * 入参：root —— 子树根
 * 返回：树深度（层数）；root 为 NULL 返回 0
 */
int getTreeDepth(CommentNode *root) {
    int maxChildDepth = 0;
    int i;

    if (root == NULL) return 0;
    if (root->childCount == 0) return 1;

    for (i = 0; i < root->childCount; i++) {
        int childDepth = getTreeDepth(root->children[i]);
        if (childDepth > maxChildDepth) {
            maxChildDepth = childDepth;
        }
    }

    return 1 + maxChildDepth;
}

/* ===================== 7.3 点赞 =====================
 * 功能：评论点赞数 +1，并打印当前点赞数
 * 入参：comment —— 要点赞的评论节点
 */
void likeComment(CommentNode *comment) {
    if (comment == NULL) {
        printf("评论不存在！\n");
        return;
    }

    comment->likeCount++;
    printf("评论 %d 点赞成功！当前点赞数：%d\n", comment->id, comment->likeCount);
}

/* ===================== 7.4 键盘输入评论内容与作者 =====================
 * 功能：读取一行评论内容、一行作者名，并去掉结尾换行符
 * 入参：content —— 内容缓冲区；author —— 作者缓冲区
 */
void inputCommentInfo(char *content, char *author) {
    printf("请输入评论内容：");
    readLine(content, MAX_CONTENT_LEN);
    printf("请输入作者名称：");
    readLine(author, MAX_AUTHOR_LEN);
}

/* ===================== 8.1 主菜单 ===================== */
void showMainMenu(void) {
    printf("\n========== 评论系统 ==========\n");
    printf("1. 添加主评论\n");
    printf("2. 添加回复\n");
    printf("3. 显示所有评论\n");
    printf("4. 查找评论\n");
    printf("5. 删除评论\n");
    printf("6. 点赞评论\n");
    printf("7. 统计信息\n");
    printf("0. 退出程序\n");
    printf("================================\n");
    printf("请选择操作：");
}

/* ===================== 8.2 查找子菜单 ===================== */
void showSearchMenu(void) {
    printf("\n========== 查找评论 ==========\n");
    printf("1. 根据ID查找\n");
    printf("2. 根据作者查找\n");
    printf("0. 返回主菜单\n");
    printf("================================\n");
    printf("请选择操作：");
}

/* ===================== 第九阶段：主程序整合 =====================
 * 主循环驱动：主菜单 → 查找子菜单（按 ID / 按作者）。
 * 改进点：
 *   1) 原文用 goto main_menu 跳出双层循环，这里改成 back 标志位 + break；
 *   2) 菜单选项统一走 readInt，不再混用 scanf("%d") + getchar()；
 *   3) 按作者查找在整棵森林范围内收集，避免逐棵树重复打印标题。
 */
int main(void) {
    CommentSystem system;
    int choice;
    int subChoice;
    int id;
    char content[MAX_CONTENT_LEN];
    char author[MAX_AUTHOR_LEN];
    CommentNode *node;
    int i;

    initCommentSystem(&system);
    printf("欢迎使用评论系统！\n");

    while (1) {
        showMainMenu();
        choice = readInt();

        switch (choice) {
        case 1: {   /* 添加主评论 */
            CommentNode *newComment;
            inputCommentInfo(content, author);
            newComment = createCommentNode(system.nextId++, content, author);
            if (newComment != NULL) {
                addRootComment(&system, newComment);
            }
            break;
        }

        case 2: {   /* 添加回复 */
            CommentNode *newReply;
            printf("请输入父评论ID：");
            id = readInt();
            node = findCommentInSystem(&system, id);
            if (node == NULL) {
                printf("未找到 ID 为 %d 的评论！\n", id);
                break;
            }
            inputCommentInfo(content, author);
            newReply = createCommentNode(system.nextId++, content, author);
            if (newReply != NULL) {
                addReply(node, newReply);
            }
            break;
        }

        case 3:   /* 显示所有评论 */
            displayAllComments(&system);
            break;

        case 4: {   /* 查找评论 */
            int back = 0;
            while (!back) {
                showSearchMenu();
                subChoice = readInt();

                switch (subChoice) {
                case 1: {   /* 按 ID 查找 */
                    printf("请输入评论ID：");
                    id = readInt();
                    node = findCommentInSystem(&system, id);
                    if (node != NULL) {
                        printf("\n找到评论：\n");
                        displayComment(node, 0);
                    } else {
                        printf("未找到 ID 为 %d 的评论！\n", id);
                    }
                    break;
                }

                case 2: {   /* 按作者查找 */
                    CommentNode *results[100];
                    int count = 0;
                    int j;
                    printf("请输入作者名称：");
                    readLine(author, MAX_AUTHOR_LEN);

                    for (i = 0; i < system.rootCount; i++) {
                        findCommentsByAuthor(system.rootComments[i], author,
                                             results, &count, 100);
                    }

                    if (count == 0) {
                        printf("没有找到作者 \"%s\" 的评论。\n", author);
                    } else {
                        printf("\n作者 \"%s\" 的所有评论：\n", author);
                        for (j = 0; j < count; j++) {
                            displayComment(results[j], 0);
                            printf("\n");
                        }
                    }
                    break;
                }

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

        case 5:   /* 删除评论 */
            printf("请输入要删除的评论ID：");
            id = readInt();
            deleteCommentFromSystem(&system, id);
            break;

        case 6:   /* 点赞评论 */
            printf("请输入要点赞的评论ID：");
            id = readInt();
            node = findCommentInSystem(&system, id);
            if (node != NULL) {
                likeComment(node);
            } else {
                printf("未找到 ID 为 %d 的评论！\n", id);
            }
            break;

        case 7: {   /* 统计信息 */
            int total = countTotalComments(&system);
            int maxDepth = 0;
            printf("\n========== 统计信息 ==========\n");
            printf("主评论数量：%d\n", system.rootCount);
            printf("总评论数量：%d\n", total);
            if (system.rootCount > 0) {
                printf("平均每主评论回复数：%.2f\n",
                       (double)(total - system.rootCount) / system.rootCount);
            }
            for (i = 0; i < system.rootCount; i++) {
                int d = getTreeDepth(system.rootComments[i]);
                if (d > maxDepth) maxDepth = d;
            }
            printf("评论树最大深度：%d 层\n", maxDepth);
            printf("==============================\n\n");
            break;
        }

        case 0: {   /* 退出程序：级联释放全部节点与根数组 */
            printf("感谢使用，再见！\n");
            for (i = 0; i < system.rootCount; i++) {
                deleteComment(system.rootComments[i]);
            }
            free(system.rootComments);
            system.rootComments = NULL;
            return 0;
        }

        default:
            printf("无效的选择，请重新输入！\n");
            break;
        }
    }

    return 0;
}
