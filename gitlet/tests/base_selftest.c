/*
 * tests/base_selftest.c —— 底座层自测（组长维护）
 *
 * 覆盖：init / 仓库读写 / 提交序列化 / 图算法（isAncestor、findCommonAncestor、
 *       listAllCommits）/ blob 存取 / 工作区同步。
 *
 * 用法（在 gitlet/ 目录下）：
 *     gcc -std=c11 -Wall -Wextra -o selftest tests/base_selftest.c gitlet.c
 *     ./selftest            （Windows：.\selftest.exe）
 *
 * 注意：自测会在当前目录下新建 _selftest_tmp 并切进去，跑完不会自动删除。
 */

#include "../gitlet.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define CHDIR(p) _chdir(p)
#else
#include <unistd.h>
#define CHDIR(p) chdir(p)
#endif

static int failures;

/* 拷贝定长哈希并补 '\0' */
#define TERM(dst, src) do { \
        strncpy((dst), (src), HASH_LEN); \
        (dst)[HASH_LEN] = '\0'; \
    } while (0)

static void check(int cond, const char *msg)
{
    if (cond) {
        printf("[PASS] %s\n", msg);
    } else {
        printf("[FAIL] %s\n", msg);
        failures++;
    }
}

/* 每次跑之前清掉上次留下的测试目录，避免残留状态造成假失败 */
static void wipeTestDir(const char *p)
{
    char cmd[MAX_PATH_LEN + 64];
#ifdef _WIN32
    snprintf(cmd, sizeof(cmd), "cmd /c rmdir /s /q \"%s\" > nul 2>&1", p);
#else
    snprintf(cmd, sizeof(cmd), "rm -rf \"%s\"", p);
#endif
    system(cmd);
}

/* 造一个提交：内容 = 消息 + 时间 + 父，哈希唯一 */
static void mkCommit(Commit *c, const char *msg, const char *parent, long ts)
{
    char buf[MAX_MESSAGE_LEN + 64];

    memset(c, 0, sizeof(*c));
    strncpy(c->message, msg, MAX_MESSAGE_LEN);
    if (parent) TERM(c->parent_hash, parent);
    c->timestamp = ts;
    snprintf(buf, sizeof(buf), "%s|%ld|%s", msg, ts, parent ? parent : "-");
    computeHash(buf, c->hash);
    saveCommit(c);
}

int main(void)
{
    Repository *repo;
    Commit *c1, *c2, *c3, *c3b, *head;
    char hash1[HASH_LEN + 1], hash2[HASH_LEN + 1], hash3[HASH_LEN + 1], hash3b[HASH_LEN + 1];
    char ancestor[HASH_LEN + 1];
    char blobs[16][HASH_LEN + 1];
    char blob_hash[HASH_LEN + 1];
    char content[64];
    int n;

    wipeTestDir("_selftest_tmp");
    createDirectory("_selftest_tmp");
    if (CHDIR("_selftest_tmp") != 0) {
        printf("[FAIL] cannot chdir into _selftest_tmp\n");
        return 1;
    }

    repo = (Repository *)malloc(sizeof(Repository));
    c1 = (Commit *)malloc(sizeof(Commit));
    c2 = (Commit *)malloc(sizeof(Commit));
    c3 = (Commit *)malloc(sizeof(Commit));
    c3b = (Commit *)malloc(sizeof(Commit));
    head = (Commit *)malloc(sizeof(Commit));
    if (!repo || !c1 || !c2 || !c3 || !c3b || !head) {
        printf("[FAIL] out of memory\n");
        return 1;
    }

    /* ---- init ---- */
    check(gitletInit() == 0, "gitletInit() 首次初始化返回 0");
    check(repoExists(), "init 后 branches.txt 存在");
    check(gitletInit() != 0, "重复 init 被拒绝");

    /* ---- 提交序列化 ---- */
    mkCommit(c1, "first commit", NULL, 1000);
    TERM(hash1, c1->hash);
    check(commitExists(hash1), "saveCommit/commitExists 一致");
    check(loadCommit(hash1, c2) == 0, "loadCommit 能读回");
    check(strcmp(c2->message, "first commit") == 0, "消息序列化无损");

    mkCommit(c2, "second commit", hash1, 2000);
    TERM(hash2, c2->hash);
    mkCommit(c3, "branch A", hash2, 3000);
    TERM(hash3, c3->hash);
    mkCommit(c3b, "branch B", hash2, 3100);
    TERM(hash3b, c3b->hash);

    /* ---- 仓库读写 + HEAD ---- */
    memset(repo, 0, sizeof(*repo));
    strncpy(repo->current_branch, "master", MAX_NAME_LEN);
    strncpy(repo->branches[0].name, "master", MAX_NAME_LEN);
    TERM(repo->branches[0].head_hash, hash2);
    repo->branch_count = 1;
    strncpy(repo->staging.added_files[0], "a.txt", MAX_PATH_LEN);
    TERM(repo->staging.added_hashes[0], hash1);
    repo->staging.added_count = 1;
    check(saveRepository(repo) == 0, "saveRepository 成功");

    memset(repo, 0, sizeof(*repo));
    check(loadRepository(repo) == 0, "loadRepository 成功");
    check(strcmp(repo->current_branch, "master") == 0, "当前分支读回正确");
    check(repo->branch_count == 1 && strcmp(repo->branches[0].head_hash, hash2) == 0,
          "分支指针读回正确");
    check(repo->staging.added_count == 1 &&
              strcmp(repo->staging.added_files[0], "a.txt") == 0 &&
              strcmp(repo->staging.added_hashes[0], hash1) == 0,
          "暂存区条目录回正确");

    check(getHeadCommit(head) == 0 && strcmp(head->hash, hash2) == 0, "getHeadCommit 指向 HEAD");

    /* ---- 图算法 ---- */
    check(isAncestor(hash1, hash3), "isAncestor：祖父是祖先");
    check(isAncestor(hash2, hash3), "isAncestor：父是祖先");
    check(!isAncestor(hash3, hash1), "isAncestor：方向反了应为 false");
    check(!isAncestor(hash3, hash3b), "isAncestor：兄弟互不为祖先");

    check(findCommonAncestor(hash3, hash3b, ancestor) == 0 && strcmp(ancestor, hash2) == 0,
          "findCommonAncestor：两支的公共祖先是 hash2");
    check(findCommonAncestor(hash3, hash2, ancestor) == 0 && strcmp(ancestor, hash2) == 0,
          "findCommonAncestor：一支是另一支祖先时返回该祖先");

    n = listAllCommits(blobs, 16);
    check(n == 4, "listAllCommits 数量为 4");
    check(n == 4 && strcmp(blobs[0], hash3b) == 0, "listAllCommits 按时间从新到旧排序");

    /* ---- blob 与工作区同步 ---- */
    check(writeFileContent("f.txt", "hello gitlet", 12) == 0, "写工作区文件");
    check(saveBlobFromFile("f.txt", blob_hash) == 0, "saveBlobFromFile 成功");
    check(deleteFile("f.txt") == 0, "删除工作区文件");
    check(restoreBlobToFile(blob_hash, "f.txt") == 0, "restoreBlobToFile 成功");
    memset(content, 0, sizeof(content));
    check(readFileContent("f.txt", content, sizeof(content)) == 12 &&
              strcmp(content, "hello gitlet") == 0,
          "blob 往返内容一致");
    check(hashFile("f.txt", ancestor) == 0 && strcmp(ancestor, blob_hash) == 0,
          "hashFile 与 saveBlobFromFile 结果一致");

    /* ---- 路径工具 ---- */
    {
        char p[MAX_PATH_LEN * 2];
        char sep;
        joinPath(p, sizeof(p), ".gitlet", "commits");
#ifdef _WIN32
        sep = '\\';
#else
        sep = '/';
#endif
        check(p[strlen(".gitlet")] == sep, "joinPath 使用系统分隔符");
        check(strcmp(pathBaseName("a/b/c.txt"), "c.txt") == 0, "pathBaseName 取文件名");
        check(sameName("./a.txt", "a.txt"), "sameName 忽略目录前缀");
    }

    free(repo);
    free(c1);
    free(c2);
    free(c3);
    free(c3b);
    free(head);

    printf("\n==== 底座自测结束：%d 项失败 ====\n", failures);
    return failures == 0 ? 0 : 1;
}

