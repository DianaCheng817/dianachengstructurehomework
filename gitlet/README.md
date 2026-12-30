# 作业一：实现 Gitlet（C 语言版本控制系统）

> **课程**：26-27-1 数据结构课程设计大作业　**作业一**（四选一，难度 ★★★★★，古法约 60 小时）
> **题目来源**：老师文档《C-Gitlet设计文档》《C-Gitlet实现步骤》，原型为 UC Berkeley CS61B Project 2
> **涉及数据结构**：链表（提交链）、树（分支与合并）、哈希（内容寻址）、数组（文件列表）
> **小组**：三人组，组长 f25011102（不负责答辩）

---

## 1. 当前进度

| 模块 | 负责人 | 状态 |
|---|---|---|
| 接口 `gitlet.h`（常量 / 结构体 / 函数声明） | 组长 | ✅ 已冻结 |
| 工具层（哈希、文件、路径、目录） | 组长 | ✅ 已完成并自测 |
| 仓库层（`branches.txt` / `staging.txt` / `remotes.txt` 读写） | 组长 | ✅ 已完成并自测 |
| 提交序列化（`loadCommit` / `saveCommit`） | 组长 | ✅ 已完成并自测 |
| 图算法（`isAncestor` / `findCommonAncestor` / `listAllCommits`） | 组长 | ✅ 已完成并自测 |
| blob 与工作区同步（`saveBlobFromFile` / `restoreBlobToFile` / `clearWorkingDirectory` / `hasUncommittedChanges`） | 组长 | ✅ 已完成并自测 |
| `gitlet init` | 组长 | ✅ 已实现 |
| `gitlet_main.c` 命令解析与分发 | 组长 | ✅ 已完成 |
| `add` `rm` `commit` `log` `global-log` `find` `status` | **组员 B** | ✅ 已由组员 B 实现并自测（提交 `c5e5109`，25+ 项全绿） |
| `branch` `rm-branch` `checkout×3` `reset` `merge` | **组长**（原组员 C 的编码任务） | ✅ 已实现并自测（40 项） |
| 远程命令 `add-remote` `push` `fetch` `pull` | 加分项 | ⬜ 主体完成后再做 |
| 实验报告（正式提交件放仓库根目录 `doc/`） | 全体，组员 C 主笔、组长统稿 | 🔄 编写中 |

**自测结果：三套自测全部通过（底座 29 项 + 提交线 25+ 项 + 分支线 40 项）；主程序 `-Wall -Wextra` 零警告（`tests/cmd_b_selftest.c` 有一处 `fileno` 隐式声明警告，仅警告不影响结果）。**

---

## 2. 目录结构

```
gitlet/
├── gitlet.h              接口（冻结；改签名必须先跟组长说）
├── gitlet.c              实现（分 8 个区，按负责人分区，只改自己那段）
├── gitlet_main.c         命令行解析与分发（组长）
├── Makefile
├── tests/
│   ├── base_selftest.c   底座自测（29 项）
│   ├── cmd_b_selftest.c  提交线命令自测（组员 B）
│   └── cmd_c_selftest.c  分支线命令自测（40 项）
├── doc/                  报告写作说明（正式提交件放仓库根目录 doc/）
└── README.md
```

`gitlet.c` 的分区顺序：`0 内部小工具 → 1 工具层 → 2 仓库层 → 3 图算法 → 4 blob 与工作区 → 5 init（组长）→ 6 组员 B → 7 组员 C → 8 远程（加分项）`。**改代码请只改自己负责的那一段**，避免三个人互相覆盖。

---

## 3. 编译与运行

Windows + Code::Blocks 自带 MinGW（gcc 4.9.2）——注意它的 `as.exe` 有问题，必须带 `-B`：

```powershell
cd gitlet
gcc -B "C:/Program Files (x86)/CodeBlocks/MinGW/bin/" -std=c11 -Wall -Wextra -o gitlet.exe gitlet_main.c gitlet.c
.\gitlet.exe init
```

Linux / macOS / 装了新版 MinGW 的机器：

```bash
make            # 等价于 gcc -std=c11 -Wall -Wextra -O2 -o gitlet gitlet_main.c gitlet.c
./gitlet init
```

跑底座自测：

```powershell
gcc -B "C:/Program Files (x86)/CodeBlocks/MinGW/bin/" -std=c11 -Wall -Wextra -o selftest.exe tests/base_selftest.c gitlet.c
.\selftest.exe

gcc -B "C:/Program Files (x86)/CodeBlocks/MinGW/bin/" -std=c11 -Wall -Wextra -o selftest_c.exe tests/cmd_c_selftest.c gitlet.c
.\selftest_c.exe
```

> 两套自测都会在当前目录新建临时目录（`_selftest_tmp/`、`_selftest_c_tmp/`），里面再建 `.gitlet`，跑完不会自动删，可以手动清掉。

---

## 4. 接口契约（组员 B / C 必读）

### 4.1 可直接调用的底座函数

| 你要做的事 | 用这些函数 |
|---|---|
| 读/写仓库状态（分支、暂存区、远程） | `loadRepository` / `saveRepository` |
| 读/写某个提交 | `loadCommit` / `saveCommit` / `commitExists` |
| 拿当前分支 HEAD | `getHeadCommit` |
| 找分支下标 / 判暂存区状态 / 找提交里某文件 | `findBranch` / `stagingHasAdded` / `stagingHasRemoved` / `commitFindFile` |
| 把工作区文件存成 blob | `saveBlobFromFile(filepath, hash_out)` |
| 把 blob 还原成工作区文件 | `restoreBlobToFile(hash, filepath)`（会自动建父目录） |
| 清空工作区（保留 `.gitlet`） | `clearWorkingDirectory` |
| 判断有无未提交改动 | `hasUncommittedChanges` |
| 合并时的历史判定 | `isAncestor` / `findCommonAncestor` / `listAllCommits` |
| 路径处理 | `normalizePath` / `joinPath` / `pathBaseName` / `sameName` |

**内存提醒**：`sizeof(Commit) ≈ 265 KB`、`sizeof(Repository) ≈ 520 KB`，**一律 `malloc`，不要写在栈上**（写了会在 Windows 上直接栈溢出）。

### 4.2 `.gitlet` 磁盘格式（组长已定，B/C 不要改）

```
.gitlet/
├── commits/<commit_hash>    每个提交一个文本文件
├── blobs/<blob_hash>        文件内容（哈希即文件名，天然去重）
├── branches/                预留目录（分支指针实际存在 branches.txt）
├── staging/staging.txt      暂存区
├── remotes/                 预留目录（远程登记实际存在 remotes.txt）
├── branches.txt             当前分支 + 所有分支指针
└── remotes.txt              远程登记
```

`commits/<hash>` 格式：

```
hash:<8 位十六进制>
parent:<父哈希 或 ->
merge:<第二父哈希 或 ->
date:<Unix 秒>
message:<单行消息>
files:<文件数量>
file:<blob_hash> <相对路径>
file:<blob_hash> <相对路径>
```

`branches.txt`：

```
current master
master <哈希>
feature <哈希>
```

`staging.txt`：

```
add <blob_hash> <路径>
rm <路径>
```

`remotes.txt`：

```
<远程名> <对方 .gitlet 路径>
```

### 4.3 哈希规则

- `computeHash(str)` / `computeHashBytes(data, len)` / `hashFile(path)` 统一用 **djb2**（`h = h*33 + c`），输出 8 位十六进制。
- blob 哈希 = **文件内容字节的哈希**（`hashFile`），所以内容相同的文件自动共用同一个 blob。
- 提交哈希建议 = `computeHash("消息|时间戳|父哈希")`（`tests/base_selftest.c` 里的 `mkCommit` 就是这么造的），**保证唯一即可，不要求和真实 git 一致**。

---

## 5. 命令行为与文案（B / C 照着实现）

所有命令：未初始化目录报 `Not in an initialized Gitlet directory.`（`init` 除外）；参数个数不对报 `Incorrect operands.`；成功返回 0，失败先 `fprintf(stderr, ...)` 再返回 -1。

| 命令 | 负责人 | 必须打印的文案 / 行为要点 |
|---|---|---|
| `init` | 组长 ✅ | 已存在仓库报 `A Gitlet version-control system already exists in the current directory.` |
| `add <file>` | B | 文件不存在报 `File does not exist.`；存 blob，写入 `staging.added_*`（同名覆盖）；若在 `removed_*` 里要摘掉 |
| `rm <file>` | B | 已 staged → 直接删条目；在 HEAD 快照且未 staged → 记入 `removed_*`；都不是 → `No reason to remove the file.` |
| `commit <msg>` | B | 暂存区空 → `No changes added to the commit.`；空消息 → `Please enter a commit message.`；流程：继承父快照 → 应用 add/rm → 算哈希 → `saveCommit` → 更新分支指针 → 清空暂存区 |
| `log` | B | 从 HEAD 沿 `parent_hash` 到根；格式 `===` / `commit <hash>` / `Date: <本地时间>` / 消息 / 空行；合并提交多一行 `Merge: <父1> <父2>` |
| `global-log` | B | 用 `listAllCommits` 全量输出（时间从新到旧） |
| `find <msg>` | B | 命中输出 `Found` 行；无命中 → `Found no commit with that message.`（并返回非 0） |
| `status` | B | 三段各自按字典序：`=== Branches ===`（当前分支前加 `*`）、`=== Staged Files ===`、`=== Removed Files ===` |
| `branch <name>` | 组长 ✅ | 重名 → `A branch with that name already exists.` |
| `rm-branch <name>` | 组长 ✅ | 不存在 → `A branch with that name does not exist.`；删当前分支 → `Cannot remove the current branch.` |
| `checkout <branch>` | 组长 ✅ | 不存在 → `No such branch: <name>.`；已在该分支 → `No need to checkout the current branch.`；会被覆盖的未跟踪文件 → `There is an untracked file in the way; delete it, or add and commit it first.` |
| `checkout -- <file>` | 组长 ✅ | 从 HEAD 快照恢复；不在快照 → `File does not exist in that commit.` |
| `checkout <commit> -- <file>` | 组长 ✅ | 提交不存在 → `No commit with that id exists.`；文件不在该提交 → `File does not exist in that commit.`；**不动暂存区** |
| `reset <commit>` | 组长 ✅ | 提交不存在 → `No commit with that id exists.`；分支指针改指向 → 清工作区 → 写回快照 → 清暂存区；**未跟踪文件要保留** |
| `merge <branch>` | 组长 ✅ | 前置：分支不存在 / 合并自己 / 目标已是当前祖先（`Given branch is an ancestor of the current branch.`）/ 有未提交改动。正常三种：已是最新（不产生提交）、快进（`Current branch fast-forwarded.`）、真合并（双父提交，消息 `Merged <branch> into <current>.`；冲突按简化实现并在报告里说明） |
| `add-remote` `rm-remote` `push` `fetch` `pull` | 待定（加分项） | 路径一律用正斜杠，程序内自行转系统分隔符；重名远程报 `A remote with that name already exists.` |

---

## 6. 分工与交接

| 角色 | 负责范围 | 必须交付 |
|---|---|---|
| **组长**（f25011102） | 接口、工具层、仓库层、提交序列化、图算法、blob 同步、`init`、`main`、**分支与历史改写 7 个命令**（branch / rm-branch / checkout×3 / reset / merge）、构建、集成验收、Git 管理、报告统稿（需求/数据结构/算法/接口四章） | 本 README + 可编译工程 + 两套自测全绿 + 最终仓库地址 |
| **组员 B** | `add` `rm` `commit` `log` `global-log` `find` `status`（`gitlet.c` 第 6 区） | 7 个命令全部跑通 + 错误文案一致 + 自测 + 报告"命令实现"章节（自己的部分） |
| **组员 C** | 不再承担编码：**实验报告**（命令实现里 merge/checkout/reset 的说明、测试与运行结果、总结与分工）+ **独立复核**组长写的分支线 + **答辩或讲解视频** | 报告后半 + 用例表（实跑截图）+ 答辩/视频 |

**为什么这样分**：组长不参加答辩，所以把答辩同学原来那条编码线（分支/合并/checkout/reset，全项目最容易出错的一段）自己接了，让 C 专心做报告与答辩准备 —— 报告要讲清 merge，答辩也要讲 merge，C 把两份活打通更省时间；B 的提交线保持不动。

**交接顺序（别等）**：接口、格式、算法、分支线命令组长已全部交付 → B 只需做 `add/commit` 一条主链（D2 晚必须能两次连续提交）；C 拿到可运行工程后直接按 README 第 5 节逐条验收并截图写报告。

**协作纪律**：① 接口冻结后改签名先问组长；② 只改自己负责的分区；③ 每天合并进 `main` 且保证能编译；④ 提交信息写清"谁 + 做了什么"。

---

## 7. 已知取舍与注意

- 规格里 `MAX_BLOB_SIZE = 8192` 是单块缓冲上限，本实现改成**分块读写（4 KB 缓冲）**，因此不再限制文件大小，哈希仍然是对完整内容算的。
- `MAX_FILES = 1000`、`MAX_BRANCHES = 64`、`MAX_REMOTES = 16` 是规格里的教学简化上限，超出直接拒绝。
- `readdir` 返回顺序未定义：`log` / `global-log` **必须**用 `listAllCommits`（按时间排序）或沿父子链遍历，不能直接拿目录顺序输出。
- Windows 下路径分隔符是 `\`，所有内部路径统一过 `normalizePath`；规格里的远程路径用 `/`。
- `Commit` / `Repository` 必须 `malloc`，见 4.1 的内存提醒。

