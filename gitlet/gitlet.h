#ifndef GITLET_H
#define GITLET_H

/*
 * ============================================================
 *  C-Gitlet 接口文件（v1.0 已冻结）
 *  课程：26-27-1 数据结构课程设计大作业 · 作业一（实现 Gitlet）
 *  分工：
 *      组长（f25011102）：接口 / 工具层 / 仓库层 / 图算法 / main 调度 / init
 *      组员 B          ：add rm commit log global-log find status + blob 同步
 *      组员 C          ：branch rm-branch checkout×3 reset merge
 * ============================================================
 *
 *  工程结构：
 *      gitlet.h        接口（本文件，冻结后不得随意改动）
 *      gitlet.c        实现
 *      gitlet_main.c   命令行解析
 *      doc/            实验报告（按老师模板）
 *
 *  约定：
 *      - 返回值：0 成功，-1 失败；布尔判断用 bool。
 *      - 输入参数 const，输出参数用指针，接口不返回堆内存。
 *      - 进入函数前路径已由 normalizePath() 规范为系统分隔符。
 *      - 所有持久化数据在 .gitlet/ 下，纯文本格式，便于调试。
 *      - 所有对外错误文案用英文（与规格一致），代码注释用中文。
 *
 *  性能提醒（重要）：
 *      sizeof(Commit) ≈ 265 KB，sizeof(Repository) ≈ 520 KB。
 *      二者都禁止在栈上声明，必须 malloc 或 static。
 */

#include <stdbool.h>
#include <stddef.h>

/* ==================== 常量定义 ==================== */

#define HASH_LEN              8      /* 哈希串长度：8 位十六进制 */
#define MAX_PATH_LEN          256    /* 单条路径最大长度（含 '\0'） */
#define MAX_MESSAGE_LEN       512    /* 提交消息最大长度 */
#define MAX_NAME_LEN          128    /* 分支名 / 远程名最大长度 */
#define MAX_FILES             1000   /* 单次提交最多文件数 */
#define MAX_BLOB_SIZE         8192   /* 规格里的单块缓冲上限（实现改为分块读写，不再受此限制） */
#define MAX_BRANCHES          64     /* 仓库内最多分支数 */
#define MAX_REMOTES           16     /* 最多远程数 */
#define MAX_LINE_LEN          600    /* 序列化单行缓冲 */

#define GITLET_DIR            ".gitlet"
#define COMMITS_DIR           ".gitlet/commits"
#define BLOBS_DIR             ".gitlet/blobs"
#define BRANCHES_DIR          ".gitlet/branches"
#define STAGING_DIR           ".gitlet/staging"
#define STAGING_FILE          ".gitlet/staging/staging.txt"
#define REMOTES_DIR           ".gitlet/remotes"
#define BRANCHES_FILE         ".gitlet/branches.txt"
#define REMOTES_FILE          ".gitlet/remotes.txt"

#define EMPTY_HASH            ""     /* 无父提交 */

/* ==================== 数据结构定义 ==================== */

typedef struct Blob {
    char   hash[HASH_LEN + 1];
    size_t size;
    char   data[MAX_BLOB_SIZE + 1];
} Blob;

typedef struct Commit {
    char hash[HASH_LEN + 1];
    char parent_hash[HASH_LEN + 1];       /* 第一父提交，空串表示无父 */
    char merge_parent_hash[HASH_LEN + 1]; /* 合并提交的第二父，空串表示无 */
    char message[MAX_MESSAGE_LEN + 1];
    long timestamp;
    char files[MAX_FILES][MAX_PATH_LEN];      /* 快照内文件路径 */
    char file_hashes[MAX_FILES][HASH_LEN + 1];
    int  file_count;
} Commit;

typedef struct Branch {
    char name[MAX_NAME_LEN + 1];
    char head_hash[HASH_LEN + 1];
} Branch;

typedef struct StagingArea {
    char added_files[MAX_FILES][MAX_PATH_LEN];
    char added_hashes[MAX_FILES][HASH_LEN + 1];
    int  added_count;
    char removed_files[MAX_FILES][MAX_PATH_LEN];
    int  removed_count;
} StagingArea;

typedef struct Remote {
    char name[MAX_NAME_LEN + 1];
    char path[MAX_PATH_LEN];
} Remote;

typedef struct Repository {
    char        work_dir[MAX_PATH_LEN];   /* 当前工作目录 */
    char        current_branch[MAX_NAME_LEN + 1];
    Branch      branches[MAX_BRANCHES];
    int         branch_count;
    Remote      remotes[MAX_REMOTES];
    int         remote_count;
    StagingArea staging;
} Repository;

/* ==================== 工具层（组长） ==================== */

void computeHash(const char *str, char *output);
void computeHashBytes(const unsigned char *data, size_t len, char *output);
int  hashFile(const char *filepath, char *output);

int  readFileContent(const char *filepath, char *content, size_t max_size);
int  writeFileContent(const char *filepath, const char *content, size_t size);

bool fileExists(const char *filepath);
bool dirExists(const char *dirpath);

int  copyFile(const char *src, const char *dst);
int  deleteFile(const char *filepath);
int  createDirectory(const char *dirpath);
int  copyDirectory(const char *src, const char *dst);
int  ensureParentDir(const char *filepath);

int  getWorkingFiles(char files[][MAX_PATH_LEN], int max_count);

void normalizePath(char *path);
void joinPath(char *out, size_t out_size, const char *dir, const char *name);
const char *pathBaseName(const char *path);
bool sameName(const char *a, const char *b);

/* ==================== 仓库层（组长） ==================== */

int  loadRepository(Repository *repo);
int  saveRepository(const Repository *repo);

int  loadCommit(const char *commit_hash, Commit *commit);
int  saveCommit(const Commit *commit);
int  getHeadCommit(Commit *commit);
bool commitExists(const char *commit_hash);
bool repoExists(void);

int  findBranch(const Repository *repo, const char *name);
int  stagingHasAdded(const StagingArea *st, const char *path);
int  stagingHasRemoved(const StagingArea *st, const char *path);
int  commitFindFile(const Commit *commit, const char *path);

/* ==================== 图算法（组长） ==================== */

bool isAncestor(const char *ancestor_hash, const char *commit_hash);
int  findCommonAncestor(const char *commit1_hash, const char *commit2_hash,
                        char *ancestor_hash);
int  listAllCommits(char hashes[][HASH_LEN + 1], int max_count);

/* ==================== blob 与工作区同步（组长骨架 / 组员 B 调用） ==================== */

int  saveBlobFromFile(const char *filepath, char *blob_hash);
int  restoreBlobToFile(const char *blob_hash, const char *filepath);
int  clearWorkingDirectory(void);
bool hasUncommittedChanges(void);

/* ==================== 命令层：组长已实现 ==================== */

int gitletInit(void);

/* ==================== 命令层：组员 B ==================== */

int gitletAdd(const char *filepath);
int gitletRm(const char *filepath);
int gitletCommit(const char *message);
int gitletLog(void);
int gitletGlobalLog(void);
int gitletFind(const char *message);
int gitletStatus(void);

/* ==================== 命令层：组员 C ==================== */

int gitletBranch(const char *branch_name);
int gitletRmBranch(const char *branch_name);
int gitletCheckoutBranch(const char *branch_name);
int gitletCheckoutFile(const char *commit_id, const char *filepath);
int gitletCheckoutHeadFile(const char *filepath);
int gitletReset(const char *commit_id);
int gitletMerge(const char *branch_name);

/* ==================== 远程命令：加分项，主体完成后再做 ==================== */

int gitletAddRemote(const char *remote_name, const char *remote_path);
int gitletRmRemote(const char *remote_name);
int gitletPush(const char *remote_name, const char *remote_branch_name);
int gitletFetch(const char *remote_name, const char *remote_branch_name);
int gitletPull(const char *remote_name, const char *remote_branch_name);

int getRemotePath(const char *remote_name, char *remote_path);
int copyCommitAndAncestors(const char *commit_hash, const char *target_gitlet_dir);
int copyBlob(const char *blob_hash, const char *target_gitlet_dir);

#endif /* GITLET_H */
