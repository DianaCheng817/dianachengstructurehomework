# 数据结构课程作业（C 语言）

本仓库是数据结构课程设计作业的代码仓库，目前包含四个子项目：

| 目录 | 内容 | 教材文档 |
|---|---|---|
| 根目录（`dianachengstructurehomework.c`） | 课程设计 1：**音乐播放器**（链表 + 队列 + 两队列模拟的栈） | 《C版本-音乐播放器实现步骤》 |
| `comments/` | 课程设计 2：**模拟抖音评论系统**（多叉树） | 《模拟抖音评论系统实现》 |
| `sky/` | 课程设计 3：**天之痕数据结构闯关**（链表/树/队列/栈/排序，活动题 01–08） | 老师端 Gitee 闯关仓库 |
| `gitlet/` | **期末课程设计大作业 · 作业一：实现 Gitlet**（C 语言版版本控制系统，链表+树+哈希+数组，三人组） | 《C-Gitlet设计文档》《C-Gitlet实现步骤》 |

> **作业一（Gitlet）小组成员**：组长 **成御萌 f25011102**（`@DianaCheng817`）、组员 **藏智慧 f25011301**（`@zzh-127`）、组员 **华心怡 f25011306**（`@hahaaa520`）。实验报告在仓库根目录 `doc/`：`doc/数据结构课程设计报告-作业一-Gitlet-华心怡f25011306.docx`（提交 `5668097`，作者 `hahaaa520`）。按人查提交的方式见 [`gitlet/README.md`](gitlet/README.md) 第 6.1、6.2 节。

## 课程设计 1：音乐播放器

基于 **C 语言**的音乐播放器练习项目：用 **单链表** 管歌曲库、**链式队列** 管播放队列、**两个队列模拟的栈** 管播放历史。

本仓库源自飞书文档《C版本-音乐播放器实现步骤》，在原文的步骤框架上补全了缺失代码、修正了若干逻辑问题，并做了实际编译与运行验证。

> **当前进度**：第一～八阶段全部完成 —— 链表、队列、两队列模拟的栈、输入/随机等辅助功能、菜单与 `main` 主循环整合，已在 Windows gcc 下编译运行通过（`-Wall` 无警告）。

## 目录结构

```
music-play/
├── dianachengstructurehomework.c   # 课程设计 1：音乐播放器完整可编译源码
├── comments/
│   └── comment_system.c            # 课程设计 2：评论系统完整可编译源码
├── sky/                            # 课程设计 3：天之痕闯关（解题 .c + 老师端头文件/测试）
│   ├── linked_list/  tree/  queue/  stack/  sort/
│   ├── test.h  check.c
│   └── README.md
├── docs/
│   └── ANALYSIS.md                 # 文档内容分析 + 发现的问题
├── .gitignore
└── README.md
```

## 编译与运行

Windows + MinGW（gcc）：

```powershell
cd D:\music-play
gcc dianachengstructurehomework.c -o dianachengstructurehomework.exe -fexec-charset=GBK
.\dianachengstructurehomework.exe
```

若用的是 Code::Blocks 自带的 MinGW（gcc 4.9.2，TDM 版），它的 `mingw32\bin\as.exe` 有问题（启动即报 0xC000007B），需要显式指向 `bin` 目录，让 gcc 用另一个可用的汇编器：

```powershell
gcc -B "C:/Program Files (x86)/CodeBlocks/MinGW/bin/" dianachengstructurehomework.c -o dianachengstructurehomework.exe -fexec-charset=GBK
```

Linux / macOS 或不想让中文按 GBK 输出时：

```bash
gcc dianachengstructurehomework.c -o player && ./player
```

> `-fexec-charset=GBK` 是为了让 Windows 控制台正确显示程序里的中文字面量。若终端已是 UTF-8，去掉该参数。

## 功能

| 模块 | 数据结构 | 操作 |
|---|---|---|
| 歌曲库 | 单链表 `ListNode` | 添加 / 删除 / 修改 / 查询 / 显示 / 按名称冒泡排序 / 统计长度 / 随机取一首 |
| 播放队列 | 链式队列 `Queue`（front–rear–size） | 入队 / 出队（播放下一首）/ 显示 / 清空 / Fisher-Yates 洗牌 |
| 播放历史 | 两个队列模拟的栈 `Stack`（`Queue in` + `Queue tmp` + `size`） | 入栈 / 出栈 / 取栈顶 / 显示（最新在最上面）/ 清空 |

主菜单 5 项分别对应：歌曲管理、播放队列管理、播放历史查看、从队列播放、从歌曲库随机播放；退出时释放全部堆内存。

## 与文档阶段对应

| 文档阶段 | 内容 | 本仓库落点 |
|---|---|---|
| 一 | 项目搭建、头文件、宏定义 | 文件头 `#include` 与 `MAX_*_LEN` 宏 |
| 二 | `Song` / `ListNode` / `QueueNode`+`Queue` / `StackNode`+`Stack` | 「数据结构」段（`Stack` 改为两个队列模拟，见下） |
| 三 | 链表操作 7 个函数（其中 3.7 排序文档标为可选） | 「链表操作（歌曲库）」 |
| 四 | 队列操作 5 个函数 + 洗牌 | 「队列操作（播放队列）」 |
| 五 | 栈操作 5 个函数 | 「栈操作（播放历史）」——改用两个队列模拟栈 |
| 六 | 输入、长度、随机 | 「辅助功能」 |
| 七 | 三个菜单 | 「菜单」 |
| 八 | `main` 主循环整合 | 文件末尾 |
| 九 | 编译运行与 Git 提交 | 见上文「编译与运行」 |

## 第 5 阶段：用两个队列模拟一个栈

文档原文的播放历史用链式栈（`StackNode` + `top`），这里按要求改成 **两个队列模拟栈**：

```c
typedef struct {
    Queue in;    /* 数据队列：栈里的元素都在这 */
    Queue tmp;   /* 中转队列：出栈 / 取栈顶时临时存放 */
    int size;    /* 栈内元素个数，应始终等于 in.size */
} Stack;
```

- **入栈** `push`：新元素直接进 `in` 的队尾，O(1)；
- **出栈** `pop`：把 `in` 里前 n-1 个元素搬到 `tmp`，剩下那个就是栈顶，出队它，再交换 `in` 与 `tmp` 让数据回到 `in`，O(n)；
- **取栈顶** `peekStack`：取完要把 `tmp` 里的元素按原顺序搬回 `in`，**再把栈顶补到队尾**——顺序写反会把整段历史翻转（实测踩到过）；
- `enqueueQuiet` / `dequeueQuiet`：`enqueue`/`dequeue` 会打印"已加入播放队列"等提示，栈内部搬数据时会刷屏，所以内部用不打印的静默版本。

## 已验证

- `gcc -Wall` 编译通过，无警告；
- 冒烟测试覆盖：链表增删改查显示 → 队列入队/出队/显示/清空 → 随机播放与 Fisher-Yates 洗牌 → 播放历史（压 3 首、显示栈顶在最上、peek 不打乱顺序、连续 pop 为夜曲→稻香→晴天、空栈 pop 返回 0、clearStack 后两队列归零）→ 键盘输入一首歌。

## 注意

- 用 `% -Ns` 格式化输出时按**字节**计算宽度，中文会因为 GBK/UTF-8 双字节而出现列不对齐，属教学示例的已知局限。本项目在 3.0 用 `displayWidth` / `printPadded` 按显示列宽处理，已对齐。
- 3.7 `sortSongsByName` 用的是 `strcmp`，即按 **GBK 字节序**比较，不是拼音顺序（例如"七里香 < 晴天 < 夜曲"）。要按拼音排需另接拼音库，课程作业不做。
- 文档原版 `sortSongsByName(ListNode **head)` 的二级指针没有实际用途（并未修改头指针），这里改为 `ListNode *head`，只交换节点里的 `Song` 数据，链表结构不动。
- 输入统一走 `fgets` + `sscanf`，避免 `scanf("%d")` 后残留换行导致后续读串为空。

## 课程设计 2：模拟抖音评论系统（`comments/`）

用**多叉树**表示评论与回复的嵌套关系：每个评论是树节点，回复是子节点；整个系统是一个"森林"（多个主评论构成的树集合）。

```
comments/
└── comment_system.c     # 评论系统源码
```

> **当前进度**：第一～九阶段全部完成 —— 数据结构、树的基本操作、遍历、按 ID / 按作者查找、级联删除、计数/深度/点赞/输入辅助、菜单与 `main` 主循环整合，编译运行验证通过（`-Wall` 无警告）。

### 编译与运行

```powershell
cd comments
gcc comment_system.c -o comment_system.exe -fexec-charset=GBK -Wall
.\comment_system.exe
```

Code::Blocks 自带 MinGW 同样需要加 `-B "C:/Program Files (x86)/CodeBlocks/MinGW/bin/"`（原因见上文编译说明）。

### 常量宏

| 宏 | 值 | 含义 |
|---|---|---|
| `MAX_CONTENT_LEN` | 512 | 评论内容缓冲区大小（含 `'\0'`，约 170 个汉字） |
| `MAX_AUTHOR_LEN` | 64 | 作者名缓冲区大小（含 `'\0'`，约 21 个汉字） |
| `MAX_DEPTH` | 3 | 最大嵌套深度：0=主评论，1/2/3=回复层数，第 4 层拒绝 |
| `INIT_CHILDREN_CAPACITY` | 4 | 子节点数组初始容量，不够时按 2 倍 `realloc` |

### 与文档阶段对应

| 文档阶段 | 内容 | 状态 |
|---|---|---|
| 第一阶段 | 项目搭建、头文件、常量宏 | ✅ 已完成 |
| 第二阶段 | `CommentNode` / `CommentSystem` | ✅ 已完成 |
| 第三阶段 | 3.1 `createCommentNode`、3.2 `addReply`、3.3 `initCommentSystem` / `addRootComment` | ✅ 已完成 |
| 第四阶段 | 4.1 `displayComment`、4.2 `postOrderTraverse`、4.3 `displayAllComments` | ✅ 已完成 |
| 第五阶段 | 5.1 `findCommentById` / `findCommentInSystem`、5.2 `findCommentsByAuthor` | ✅ 已完成 |
| 第六阶段 | 6.1 `removeFromParent`、6.2 `deleteComment`、6.3 `deleteCommentFromSystem` | ✅ 已完成 |
| 第七阶段 | 7.1 计数、7.2 `getTreeDepth`、7.3 `likeComment`、7.4 `inputCommentInfo` | ✅ 已完成 |
| 第八阶段 | 8.1 `showMainMenu`、8.2 `showSearchMenu` | ✅ 已完成 |
| 第九阶段 | `main` 主循环整合 | ✅ 已完成 |

## 期末课程设计大作业 · 作业一：实现 Gitlet（`gitlet/`）

C 语言实现的简化版 Git（原型 UC Berkeley CS61B Project 2），链表（提交链）+ 树（分支与合并）+ 哈希（内容寻址）+ 数组（文件列表）。三人组作业，组长负责接口、底座层、图算法、命令解析与集成。

> **当前进度**：接口冻结，工具层/仓库层/提交序列化/图算法/blob 同步全部实现；`init`、命令解析、提交七个命令（`add`/`rm`/`commit`/`log`/`global-log`/`find`/`status`，组员 B 完成）、分支与历史改写全组命令（`branch`/`rm-branch`/`checkout×3`/`reset`/`merge`，组长完成）、远程加分命令（`add-remote`/`rm-remote`/`push`/`fetch`/`pull`，组长完成）均已实现，四套自测（底座 29 项 + 提交线 25+ 项 + 分支线 40 项 + 远程 22 项）全绿、`-Wall -Wextra` 零警告；剩余实验报告，报告由组员 C 主笔、组长统稿，答辩/讲解视频由组员 C 交付。**实验报告正式提交件放在仓库根目录 `doc/`（老师要求：根目录新建 doc 目录放报告）**。

编译运行、`.gitlet` 磁盘格式、每条命令的规定文案与三人分工见 [`gitlet/README.md`](gitlet/README.md)。


