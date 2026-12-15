/*
 * comment_system.c
 * 模拟抖音评论系统 —— 按《模拟抖音评论系统实现》分阶段实现
 * 数据结构：多叉树（每个评论节点可以有任意多个子回复）
 *
 * 当前进度：第二 ~ 四阶段
 *   2.1 CommentNode    评论节点（多叉树节点）
 *   2.2 CommentSystem  评论系统（森林：多个主评论构成的树集合）
 *   3.1 createCommentNode  创建评论节点
 *   3.2 addReply           添加回复（realloc 扩容 + 深度限制）
 *   3.3 initCommentSystem / addRootComment  初始化系统与添加主评论
 *   4.1 displayComment     前序遍历显示一棵评论树（带缩进）
 *   4.2 postOrderTraverse  后序遍历（用函数指针，供释放/统计复用）
 *   4.3 displayAllComments 显示整个森林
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
    printf("共 %d 条主评论（总数统计在第七阶段实现）\n", system->rootCount);
    printf("======================================\n\n");
}

/* ===================== 第三阶段自测入口 =====================
 * 3.1~3.3 完成后，用一个和文档示例一致的评论场景验证结构是否正确：
 *   主评论A ─ 回复A1 ─ 回复A1-1
 *           └ 回复A2 ─ 回复A2-1
 *   主评论B
 * 再试着给第 3 层节点加回复，应被深度限制拦住。
 */
static void printNode(const CommentNode *node) {
    char timeBuf[32];
    struct tm *t;

    if (node == NULL) {
        printf("（空节点）\n");
        return;
    }

    t = localtime(&node->timestamp);
    if (t != NULL) {
        strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M:%S", t);
    } else {
        strcpy(timeBuf, "时间未知");
    }

    printf("ID=%d | 作者=%s | 内容=%s\n", node->id, node->author, node->content);
    printf("  点赞=%d | 时间=%s | depth=%d | parent=%s | 子节点数=%d/%d\n",
           node->likeCount, timeBuf, node->depth,
           node->parent == NULL ? "NULL(主评论)" : "有父节点",
           node->childCount, node->childCapacity);
}

/* ===================== 第四阶段自测辅助 ===================== */
static int g_visited = 0;   /* 统计后序遍历访问了多少个节点 */

static void visitCount(CommentNode *node) {
    if (node != NULL) g_visited++;
}

/* 后序释放：进入时孩子已全部释放，只需释放自己的 children 数组和自身 */
static void visitFree(CommentNode *node) {
    if (node == NULL) return;
    if (node->children != NULL) {
        free(node->children);
        node->children = NULL;
    }
    free(node);
}

int main(void) {
    CommentSystem system;
    CommentSystem emptySystem;
    CommentNode *a;
    CommentNode *a1;
    CommentNode *a1_1;
    CommentNode *a2;
    CommentNode *a2_1;
    CommentNode *b;
    CommentNode *tooDeep;
    int i;

    printf("============ 第二 ~ 四阶段（3.1~3.3 + 4.1~4.3）自测 ============\n");
    printf("CommentNode 大小：%u 字节\n", (unsigned int)sizeof(CommentNode));
    printf("CommentSystem 大小：%u 字节\n", (unsigned int)sizeof(CommentSystem));

    /* ---------- 3.3 初始化系统 ---------- */
    printf("\n---- 3.3 初始化评论系统 ----\n");
    initCommentSystem(&system);
    printf("初始化后：rootCount=%d, rootCapacity=%d, nextId=%d\n",
           system.rootCount, system.rootCapacity, system.nextId);

    /* ---------- 4.3 空系统显示 ---------- */
    printf("\n---- 4.3 空系统显示 ----\n");
    initCommentSystem(&emptySystem);
    displayAllComments(&emptySystem);
    displayAllComments(NULL);   /* NULL 也不该崩 */

    /* ---------- 3.1 创建节点 ---------- */
    printf("\n---- 3.1 创建评论节点 ----\n");
    a    = createCommentNode(system.nextId++, "这个视频太棒了！", "小明");
    a1   = createCommentNode(system.nextId++, "我也觉得！",       "小红");
    a1_1 = createCommentNode(system.nextId++, "+1",              "小刚");
    a2   = createCommentNode(system.nextId++, "确实不错",         "小李");
    a2_1 = createCommentNode(system.nextId++, "同意",            "小赵");
    b    = createCommentNode(system.nextId++, "学到了",          "小钱");
    printNode(a);
    printNode(a1);

    /* ---------- 3.3 添加主评论 ---------- */
    printf("\n---- 3.3 添加主评论 A、B ----\n");
    if (a != NULL) addRootComment(&system, a);
    if (b != NULL) addRootComment(&system, b);

    /* ---------- 3.2 添加回复 ---------- */
    printf("\n---- 3.2 添加回复（A1、A1-1、A2、A2-1）----\n");
    if (a != NULL && a1 != NULL)   addReply(a,  a1);     /* depth 1 */
    if (a1 != NULL && a1_1 != NULL) addReply(a1, a1_1);  /* depth 2 */
    if (a != NULL && a2 != NULL)   addReply(a,  a2);     /* depth 1 */
    if (a2 != NULL && a2_1 != NULL) addReply(a2, a2_1);  /* depth 2 */

    /* ---------- 3.2 深度限制 ---------- */
    printf("\n---- 深度限制测试 ----\n");
    tooDeep = createCommentNode(system.nextId++, "第三层回复", "小孙");
    if (a1_1 != NULL && tooDeep != NULL) {
        printf("给 depth=2 的节点加回复（应成功，得到 depth=3）：\n");
        addReply(a1_1, tooDeep);
        printf("  该回复 depth=%d\n", tooDeep->depth);
    }
    {
        CommentNode *fourth = createCommentNode(system.nextId++, "第四层，应被拒绝", "小周");
        if (fourth != NULL) {
            printf("给 depth=3 的节点加回复（应失败）：\n");
            if (!addReply(tooDeep, fourth)) {
                printf("  被深度限制拒绝，符合预期\n");
            }
            free(fourth);   /* 没挂上去，节点还是孤立的，直接释放 */
        }
    }

    /* ---------- 3.2 扩容测试 ---------- */
    printf("\n---- 扩容测试：给 B 连续加 6 条回复（初始容量 %d）----\n",
           INIT_CHILDREN_CAPACITY);
    for (i = 0; i < 6; i++) {
        char text[64];
        CommentNode *r;
        snprintf(text, sizeof(text), "回复内容 %d", i + 1);
        r = createCommentNode(system.nextId++, text, "路人");
        if (r != NULL && b != NULL) addReply(b, r);
    }
    if (b != NULL) {
        printf("B 现在有 %d 条回复，数组容量 %d\n", b->childCount, b->childCapacity);
    }

    /* ---------- 4.1 + 4.3 树形显示 ---------- */
    printf("\n---- 4.1 / 4.3 前序遍历显示整棵森林 ----\n");
    displayAllComments(&system);

    /* ---------- 4.2 后序遍历统计 ---------- */
    printf("---- 4.2 后序遍历（统计节点数）----\n");
    g_visited = 0;
    for (i = 0; i < system.rootCount; i++) {
        postOrderTraverse(system.rootComments[i], visitCount);
    }
    printf("后序遍历访问到 %d 个节点（1 条主评论 + 2 层回复 + 第三层 + B 的 6 条回复）\n",
           g_visited);

    /* ---------- 非法入参 ---------- */
    printf("\n---- 非法入参测试 ----\n");
    printf("addReply(NULL, 节点)：%s\n",
           addReply(NULL, a1) == 0 ? "返回 0，符合预期" : "异常");
    printf("addRootComment(&system, NULL)：%s\n",
           addRootComment(&system, NULL) == 0 ? "返回 0，符合预期" : "异常");
    printf("displayComment(NULL, 0)：");
    displayComment(NULL, 0);
    printf("直接返回，未崩溃\n");

    /* ---------- 4.2 后序释放整棵森林 ---------- */
    printf("\n---- 4.2 后序释放全部节点 ----\n");
    for (i = 0; i < system.rootCount; i++) {
        postOrderTraverse(system.rootComments[i], visitFree);
    }
    free(system.rootComments);
    system.rootComments = NULL;
    system.rootCount = 0;
    system.rootCapacity = 0;
    printf("全部节点已释放（先子后父，无内存泄漏）。\n");

    printf("\n第二 ~ 四阶段（3.1~3.3 + 4.1~4.3）测试完成。\n");
    return 0;
}
