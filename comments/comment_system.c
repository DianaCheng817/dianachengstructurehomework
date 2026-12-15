/*
 * comment_system.c
 * 模拟抖音评论系统 —— 按《模拟抖音评论系统实现》分阶段实现
 * 数据结构：多叉树（每个评论节点可以有任意多个子回复）
 *
 * 当前进度：第二、三阶段（3.1 创建评论节点）
 *   2.1 CommentNode    评论节点（多叉树节点）
 *   2.2 CommentSystem  评论系统（森林：多个主评论构成的树集合）
 *   3.1 createCommentNode  创建评论节点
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

/* ===================== 第三阶段自测入口 =====================
 * 目前只实现了 3.1，先验证：节点能创建、字段初始化正确、超长内容会被截断。
 * 后续阶段会逐步替换成完整的评论系统测试。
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
    printf("  点赞=%d | 时间=%s | depth=%d | parent=%s | 子节点数=%d | 容量=%d\n",
           node->likeCount, timeBuf, node->depth,
           node->parent == NULL ? "NULL(主评论)" : "有父节点",
           node->childCount, node->childCapacity);
}

int main(void) {
    CommentNode *n1;
    CommentNode *n2;
    CommentNode *n3;
    char longText[MAX_CONTENT_LEN + 200];

    printf("============ 第二阶段 + 3.1 自测 ============\n");
    printf("CommentNode 大小：%u 字节\n", (unsigned int)sizeof(CommentNode));
    printf("CommentSystem 大小：%u 字节\n", (unsigned int)sizeof(CommentSystem));

    /* --- 正常创建 --- */
    printf("\n---- 创建两个正常节点 ----\n");
    n1 = createCommentNode(1, "这个视频太棒了！", "小明");
    n2 = createCommentNode(2, "学到了", "小红");

    printNode(n1);
    printNode(n2);

    /* --- 超长内容：应被截断而不是越界 --- */
    printf("\n---- 超长内容截断测试 ----\n");
    memset(longText, 'A', sizeof(longText) - 1);   /* 造 700 个 'A' */
    longText[sizeof(longText) - 1] = '\0';

    n3 = createCommentNode(3, longText, "超长测试员");
    if (n3 != NULL) {
        printf("输入长度=%u，实际存入长度=%u（上限 %d）\n",
               (unsigned int)strlen(longText),
               (unsigned int)strlen(n3->content),
               MAX_CONTENT_LEN - 1);
        printf("末尾是否为 '\\0'：%s\n",
               n3->content[MAX_CONTENT_LEN - 1] == '\0' ? "是" : "否（异常）");
    }

    /* --- 非法入参 --- */
    printf("\n---- 非法入参测试 ----\n");
    printf("传入 NULL 内容：%s\n",
           createCommentNode(4, NULL, "某人") == NULL ? "返回 NULL，符合预期" : "异常");

    /* --- 释放 --- */
    free(n1);
    free(n2);
    free(n3);

    printf("\n第二阶段 + 3.1 测试完成，内存已释放。\n");
    return 0;
}
