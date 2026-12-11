# music-play

基于 **C 语言**的音乐播放器练习项目：用 **单链表** 管歌曲库、**链式队列** 管播放队列、**链式栈** 管播放历史。

本仓库源自飞书文档《C版本-音乐播放器实现步骤》，在原文的步骤框架上补全了缺失代码、修正了若干逻辑问题，并做了实际编译与运行验证。

> **当前进度**：按教程分阶段推进，源码现处于 **第 1、2 阶段 + 第 3 阶段（3.1~3.6）+ 第 4 阶段（4.1~4.5 队列）+ 第 6 阶段（6.1~6.3：输入、长度、随机播放与洗牌）**；第 5 阶段（播放历史）实现方式待定。已在 Windows gcc 下编译运行通过。
> 完整功能版（链表/队列/栈全部操作 + 菜单主循环）保留在 Git 历史提交 `2e20446`，需要时执行 `git show 2e20446:dianachengstructurehomework.c` 即可取回。

## 目录结构

```
music-play/
├── dianachengstructurehomework.c   # 完整可编译源码（课程作业文件）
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
| 播放历史 | 链式栈 `Stack`（top–size） | 入栈 / 出栈 / 显示（不弹出）/ 清空，容量上限 50 条 |

主菜单 5 项分别对应：歌曲管理、播放队列管理、播放历史查看、从队列播放、从歌曲库随机播放；退出时释放全部堆内存。

## 与文档阶段对应

| 文档阶段 | 内容 | 本仓库落点 |
|---|---|---|
| 一 | 项目搭建、头文件、宏定义 | 文件头 `#include` 与 `MAX_*_LEN` 宏 |
| 二 | `Song` / `ListNode` / `QueueNode`+`Queue` / `StackNode`+`Stack` | 「数据结构」段 |
| 三 | 链表操作 7 个函数 | 「链表操作（歌曲库）」 |
| 四 | 队列操作 5 个函数 + 洗牌 | 「队列操作（播放队列）」 |
| 五 | 栈操作 5 个函数 | 「栈操作（播放历史）」 |
| 六 | 输入、长度、随机 | 「辅助功能」 |
| 七 | 三个菜单 | 「菜单」 |
| 八 | `main` 主循环整合 | 文件末尾 |
| 九 | 编译运行与 Git 提交 | 见上文「编译与运行」 |

## 已验证

- `gcc -Wall` 编译通过，无警告；
- 脚本化输入冒烟测试覆盖：添加 2 首 → 显示 → 入队 2 首 → 显示队列 → 出队播放 2 次 → 随机播放 → 查看历史（LIFO 顺序正确）→ 退出。

## 注意

- 用 `% -Ns` 格式化输出时按**字节**计算宽度，中文会因为 GBK/UTF-8 双字节而出现列不对齐，属教学示例的已知局限。
- 输入统一走 `fgets` + `sscanf`，避免 `scanf("%d")` 后残留换行导致后续读串为空。
