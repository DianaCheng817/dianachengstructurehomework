/*
 * tests/cmd_c_selftest.c —— 分支与历史改写命令自测（branch / rm-branch /
 *                           checkout×3 / reset / merge）
 *
 * 不需要组员 B 的 add/commit 就能跑：测试自己用 saveCommit + saveRepository 造仓库。
 *
 * 用法（在 gitlet/ 目录下）：
 *     gcc -B "C:/Program Files (x86)/CodeBlocks/MinGW/bin/" -std=c11 -Wall -Wextra \
 *         -o selftest_c.exe tests/cmd_c_selftest.c gitlet.c
 *     .\selftest_c.exe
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

static char HA[HASH_LEN + 1], HB[HASH_LEN + 1], HC[HASH_LEN + 1];
static char H1[HASH_LEN + 1], H2[HASH_LEN + 1], H3[HASH_LEN + 1], HM[HASH_LEN + 1];

static void term(char *dst, const char *src)
{
    strncpy(dst, src, HASH_LEN);
    dst[HASH_LEN] = '\0';
}

static void blobOf(const char *path, const char *content, char *out)
{
    writeFileContent(path, content, strlen(content));
    saveBlobFromFile(path, out);
    deleteFile(path);
}

static void mkCommit(Commit *c, const char *msg, const char *parent,
                     const char *merge, long ts, int n,
                     const char *const *paths, const char *const *hashes)
{
    char buf[MAX_MESSAGE_LEN + 64];
    int i;

    memset(c, 0, sizeof(*c));
    strncpy(c->message, msg, MAX_MESSAGE_LEN);
    if (parent) term(c->parent_hash, parent);
    if (merge) term(c->merge_parent_hash, merge);
    c->timestamp = ts;
    c->file_count = n;
    for (i = 0; i < n; ++i) {
        strncpy(c->files[i], paths[i], MAX_PATH_LEN - 1);
        term(c->file_hashes[i], hashes[i]);
    }
    snprintf(buf, sizeof(buf), "%s|%ld|%s|%s|0", msg, ts,
             parent ? parent : "-", merge ? merge : "-");
    computeHash(buf, c->hash);
    saveCommit(c);
}

static void setHead(const char *branch, const char *hash)
{
    Repository *r = (Repository *)malloc(sizeof(Repository));
    int i;
    if (!r) return;
    memset(r, 0, sizeof(*r));
    loadRepository(r);
    i = findBranch(r, branch);
    if (i < 0) {
        i = r->branch_count++;
        strncpy(r->branches[i].name, branch, MAX_NAME_LEN);
    }
    term(r->branches[i].head_hash, hash);
    saveRepository(r);
    free(r);
}

static void setCurrent(const char *branch)
{
    Repository *r = (Repository *)malloc(sizeof(Repository));
    if (!r) return;
    memset(r, 0, sizeof(*r));
    loadRepository(r);
    strncpy(r->current_branch, branch, MAX_NAME_LEN);
    saveRepository(r);
    free(r);
}

static int headIs(const char *hash)
{
    Commit *h = (Commit *)malloc(sizeof(Commit));
    int ok;
    if (!h) return 0;
    ok = getHeadCommit(h) == 0 && strcmp(h->hash, hash) == 0;
    free(h);
    return ok;
}

static int fileIs(const char *path, const char *expect)
{
    char buf[256];
    if (readFileContent(path, buf, sizeof(buf)) < 0) return 0;
    return strcmp(buf, expect) == 0;
}

int main(void)
{
    Commit *c1, *c2, *c3, *m;
    const char *p1[] = {"a.txt"};
    const char *h1[] = {HA};
    const char *p2[] = {"a.txt", "b.txt"};
    const char *h2[] = {HA, HB};
    const char *p3[] = {"a.txt", "c.txt"};
    const char *h3[] = {HA, HC};

    wipeTestDir("_selftest_c_tmp");
    createDirectory("_selftest_c_tmp");
    if (CHDIR("_selftest_c_tmp") != 0) {
        printf("[FAIL] cannot chdir\n");
        return 1;
    }

    c1 = (Commit *)malloc(sizeof(Commit));
    c2 = (Commit *)malloc(sizeof(Commit));
    c3 = (Commit *)malloc(sizeof(Commit));
    m = (Commit *)malloc(sizeof(Commit));
    if (!c1 || !c2 || !c3 || !m) return 1;

    check(gitletInit() == 0, "init 建立仓库");
    blobOf("a.txt", "A", HA);
    blobOf("b.txt", "B", HB);
    blobOf("c.txt", "C", HC);

    /* 提交链：c1(a) <- c2(a,b) ；c3(a,c) 是 c1 的另一支 */
    mkCommit(c1, "c1", NULL, NULL, 1000, 1, p1, h1);
    mkCommit(c2, "c2", c1->hash, NULL, 2000, 2, p2, h2);
    mkCommit(c3, "c3", c1->hash, NULL, 3000, 2, p3, h3);
    term(H1, c1->hash);
    term(H2, c2->hash);
    term(H3, c3->hash);
    setHead("master", H1);
    setCurrent("master");

    /* ---- branch / rm-branch ---- */
    check(gitletBranch("dev") == 0, "branch dev 成功");
    {
        Repository *r = (Repository *)malloc(sizeof(Repository));
        loadRepository(r);
        check(findBranch(r, "dev") >= 0, "dev 写入 branches");
        free(r);
    }
    check(gitletBranch("dev") != 0, "重名 branch 被拒绝");
    check(gitletRmBranch("master") != 0, "禁止删除当前分支");
    check(gitletRmBranch("nope") != 0, "删除不存在的分支报错");
    check(gitletRmBranch("dev") == 0, "rm-branch dev 成功");

    /* ---- checkout -- <file> / checkout <commit> -- <file> ---- */
    check(gitletCheckoutHeadFile("a.txt") == 0, "checkout -- a.txt 成功");
    check(fileIs("a.txt", "A"), "checkout -- a.txt 内容正确");
    check(gitletCheckoutHeadFile("zzz.txt") != 0, "checkout 快照里没有的文件报错");
    check(gitletCheckoutFile("zzzzzzzz", "a.txt") != 0, "checkout 不存在的提交报错");
    check(gitletCheckoutFile(H1, "b.txt") != 0, "checkout 该提交里没有的文件报错");
    check(gitletCheckoutFile(H2, "b.txt") == 0 && fileIs("b.txt", "B"),
          "checkout <commit> -- b.txt 从 c2 恢复成功");

    /* ---- reset：恢复快照 + 保留未跟踪文件 ---- */
    setHead("master", H2);
    writeFileContent("a.txt", "A", 1);
    writeFileContent("b.txt", "B", 1);
    writeFileContent("u.txt", "untracked", 9);
    check(gitletReset(H1) == 0, "reset 到 c1 成功");
    check(headIs(H1), "reset 后分支指针指向 c1");
    check(fileIs("a.txt", "A"), "reset 后 a.txt 保留");
    check(!fileExists("b.txt"), "reset 后 b.txt 被移除");
    check(fileIs("u.txt", "untracked"), "reset 保留未跟踪文件 u.txt");
    check(gitletReset("zzzzzzzz") != 0, "reset 不存在的提交报错");

    /* ---- merge 情况 1：目标已是祖先 ---- */
    setHead("master", H2);
    setHead("old", H1);
    writeFileContent("a.txt", "A", 1);
    writeFileContent("b.txt", "B", 1);
    deleteFile("u.txt");
    check(gitletMerge("old") == 0, "merge 已是祖先的分支返回成功");
    check(headIs(H2), "merge 已是祖先时不产生新提交");
    check(gitletMerge("master") != 0, "merge 自己报错");
    check(gitletMerge("nope") != 0, "merge 不存在的分支报错");

    /* ---- merge 情况 2：快进 ---- */
    setHead("master", H1);
    setHead("dev", H2);
    writeFileContent("a.txt", "A", 1);
    deleteFile("b.txt"); /* 让工作区严格等于 c1，否则会被判成有未提交改动 */
    check(gitletMerge("dev") == 0, "merge 快进返回成功");
    check(headIs(H2), "快进后 master 指向 c2");
    check(fileIs("b.txt", "B"), "快进后工作区出现 b.txt");

    /* ---- merge 情况 3：真合并（双父提交） ---- */
    setHead("feature", H3);
    check(gitletMerge("feature") == 0, "merge 真合并返回成功");
    check(getHeadCommit(m) == 0, "合并后能读到 HEAD");
    term(HM, m->hash);
    check(strcmp(m->hash, H2) != 0 && strcmp(m->hash, H3) != 0, "合并产生了新提交");
    check(strcmp(m->parent_hash, H2) == 0 && strcmp(m->merge_parent_hash, H3) == 0,
          "合并提交的双父分别是 master 与 feature");
    check(m->file_count == 3, "合并快照包含 3 个文件（a/b/c）");
    check(fileIs("c.txt", "C"), "合并后工作区出现 c.txt");
    check(strlen(m->message) > 0 && strstr(m->message, "Merged feature into master") != NULL,
          "合并提交消息格式正确");

    /* ---- checkout <branch> ---- */
    check(gitletCheckoutBranch("feature") == 0, "checkout feature 成功");
    {
        Repository *r = (Repository *)malloc(sizeof(Repository));
        loadRepository(r);
        check(strcmp(r->current_branch, "feature") == 0, "当前分支切换为 feature");
        free(r);
    }
    check(fileIs("c.txt", "C") && !fileExists("b.txt"), "切到 feature 后工作区为 a/c");
    check(gitletCheckoutBranch("master") == 0, "checkout 切回 master 成功");
    check(fileIs("b.txt", "B"), "切回 master 后 b.txt 回来");
    check(gitletCheckoutBranch("master") != 0, "checkout 当前分支报错");
    check(gitletCheckoutBranch("nope") != 0, "checkout 不存在的分支报错");

    free(c1);
    free(c2);
    free(c3);
    free(m);

    printf("\n==== 分支线自测结束：%d 项失败 ====\n", failures);
    return failures == 0 ? 0 : 1;
}
