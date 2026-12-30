/*
 * tests/cmd_b_selftest.c —— 组员 B 提交线自测
 *   覆盖：add / rm / commit / log / global-log / find / status
 *   以及主链与组长分支线命令（branch / checkout / merge）的衔接。
 *
 * 用法（在 gitlet/ 目录下）：
 *     gcc -B "C:/Program Files (x86)/CodeBlocks/MinGW/bin/" -std=c11 -Wall -Wextra \
 *         -o selftest_b.exe tests/cmd_b_selftest.c gitlet.c
 *     .\selftest_b.exe
 *
 * 注意：自测会在当前目录下新建 _selftest_b_tmp 并切进去，跑完不会自动删除。
 */

#include "../gitlet.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
int _fileno(FILE *_File);   /* MinGW 在 -std=c11 下会隐藏它的声明 */
#define CHDIR(p) _chdir(p)
#define DUP(fd) _dup(fd)
#define DUP2(a, b) _dup2(a, b)
#define CLOSE(fd) _close(fd)
#define FILENO(f) _fileno(f)   /* MinGW 下 -std=c11 会隐藏 POSIX 的 fileno */
#else
#include <unistd.h>
#define CHDIR(p) chdir(p)
#define DUP(fd) dup(fd)
#define DUP2(a, b) dup2(a, b)
#define CLOSE(fd) close(fd)
#define FILENO(f) fileno(f)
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

/* 捕获某条命令的 stdout / stderr 与返回值，便于校验精确文案。
 * 临时文件放在 .gitlet/ 内，避免被 getWorkingFiles 当成未跟踪文件。 */
typedef int (*CmdFn)(const char *);

static void stripCR(char *s)
{
    char *p = s, *q = s;
    while (*p) {
        if (*p != '\r') *q++ = *p;
        ++p;
    }
    *q = '\0';
}

static int capture(CmdFn fn, const char *arg,
                   char *out, size_t outsz, char *err, size_t errsz)
{
    int so = DUP(FILENO(stdout));
    int se = DUP(FILENO(stderr));
    FILE *fo = fopen(".gitlet/_b_cap_out.txt", "w+");
    FILE *fe = fopen(".gitlet/_b_cap_err.txt", "w+");
    int rc;
    size_t n;

    fflush(stdout);
    fflush(stderr);
    DUP2(FILENO(fo), FILENO(stdout));
    DUP2(FILENO(fe), FILENO(stderr));
    rc = fn(arg);
    fflush(stdout);
    fflush(stderr);
    DUP2(so, FILENO(stdout));
    DUP2(se, FILENO(stderr));
    CLOSE(so);
    CLOSE(se);

    rewind(fo);
    rewind(fe);
    out[0] = '\0';
    err[0] = '\0';
    n = fread(out, 1, outsz - 1, fo);
    out[n] = '\0';
    n = fread(err, 1, errsz - 1, fe);
    err[n] = '\0';
    stripCR(out);
    stripCR(err);
    fclose(fo);
    fclose(fe);
    return rc;
}

static int cmdAdd(const char *s) { return gitletAdd(s); }
static int cmdRm(const char *s) { return gitletRm(s); }
static int cmdCommit(const char *s) { return gitletCommit(s); }
static int cmdFind(const char *s) { return gitletFind(s); }
static int cmdLog(const char *s) { (void)s; return gitletLog(); }
static int cmdGlobalLog(const char *s) { (void)s; return gitletGlobalLog(); }
static int cmdStatus(const char *s) { (void)s; return gitletStatus(); }

static void putFile(const char *path, const char *content)
{
    writeFileContent(path, content, strlen(content));
}

int main(void)
{
    char out[8192], err[8192];
    Commit *head;
    char c1[HASH_LEN + 1], c2[HASH_LEN + 1], c3[HASH_LEN + 1];
    char c4[HASH_LEN + 1], c5[HASH_LEN + 1], cm[HASH_LEN + 1];
    char found_line[128];

    wipeTestDir("_selftest_b_tmp");
    createDirectory("_selftest_b_tmp");
    if (CHDIR("_selftest_b_tmp") != 0) {
        printf("[FAIL] cannot chdir into _selftest_b_tmp\n");
        return 1;
    }

    head = (Commit *)malloc(sizeof(Commit));
    if (!head) {
        printf("[FAIL] out of memory\n");
        return 1;
    }

    /* ---- init 与空仓库错误文案 ---- */
    check(gitletInit() == 0, "init 建立仓库");
    check(capture(cmdAdd, "missing.txt", out, sizeof(out), err, sizeof(err)) != 0 &&
              strcmp(err, "File does not exist.\n") == 0,
          "add 不存在的文件报 File does not exist.");
    check(capture(cmdCommit, "nothing", out, sizeof(out), err, sizeof(err)) != 0 &&
              strcmp(err, "No changes added to the commit.\n") == 0,
          "空暂存区 commit 报 No changes added to the commit.");
    check(capture(cmdRm, "missing.txt", out, sizeof(out), err, sizeof(err)) != 0 &&
              strcmp(err, "No reason to remove the file.\n") == 0,
          "rm 未跟踪文件报 No reason to remove the file.");
    check(capture(cmdFind, "nope", out, sizeof(out), err, sizeof(err)) != 0 &&
              strcmp(err, "Found no commit with that message.\n") == 0,
          "find 无命中报 Found no commit with that message.");
    check(capture(cmdLog, NULL, out, sizeof(out), err, sizeof(err)) != 0 &&
              strcmp(err, "No commits yet.\n") == 0,
          "无提交时 log 报 No commits yet.");
    check(capture(cmdGlobalLog, NULL, out, sizeof(out), err, sizeof(err)) != 0 &&
              strcmp(err, "No commits yet.\n") == 0,
          "无提交时 global-log 报 No commits yet.");
    /* init 后尚无分支指针（首次提交才建立 master），故 Branches 段为空 */
    check(capture(cmdStatus, NULL, out, sizeof(out), err, sizeof(err)) == 0 &&
              strcmp(out, "=== Branches ===\n\n"
                          "=== Staged Files ===\n\n"
                          "=== Removed Files ===\n\n") == 0,
          "空仓库 status 三段格式正确");

    /* ---- 第一次 add + commit ---- */
    putFile("b.txt", "BBB");
    putFile("a.txt", "AAA");
    check(gitletAdd("b.txt") == 0, "add b.txt 成功");
    check(gitletAdd("a.txt") == 0, "add a.txt 成功");
    check(capture(cmdStatus, NULL, out, sizeof(out), err, sizeof(err)) == 0 &&
              strstr(out, "=== Staged Files ===\na.txt\nb.txt\n\n") != NULL,
          "status 暂存区按字典序输出");
    check(capture(cmdCommit, "", out, sizeof(out), err, sizeof(err)) != 0 &&
              strcmp(err, "Please enter a commit message.\n") == 0,
          "空消息 commit 报 Please enter a commit message.");
    check(gitletCommit("first commit") == 0, "首次 commit 成功");
    check(getHeadCommit(head) == 0, "首次 commit 后可读取 HEAD");
    strncpy(c1, head->hash, HASH_LEN);
    c1[HASH_LEN] = '\0';
    check(strcmp(head->message, "first commit") == 0 &&
              head->parent_hash[0] == '\0' && head->file_count == 2,
          "首次提交消息/父哈希/快照文件数正确");
    check(capture(cmdStatus, NULL, out, sizeof(out), err, sizeof(err)) == 0 &&
              strcmp(out, "=== Branches ===\n*master\n\n"
                          "=== Staged Files ===\n\n"
                          "=== Removed Files ===\n\n") == 0,
          "commit 后暂存区清空");
    check(!hasUncommittedChanges(), "首次 commit 后工作区无未提交改动");

    /* ---- add 覆盖 / rm 撤销 add / rm 追踪文件 / add 撤销 rm ---- */
    putFile("a.txt", "AAA2");
    check(gitletAdd("a.txt") == 0, "修改后再次 add a.txt 成功");
    check(gitletRm("a.txt") == 0, "rm 已 staged 的 a.txt 成功");
    check(!fileExists("a.txt"), "rm 已 staged 文件时删除工作区副本");
    check(capture(cmdCommit, "should fail", out, sizeof(out), err, sizeof(err)) != 0 &&
              strcmp(err, "No changes added to the commit.\n") == 0,
          "撤销 add 后暂存区为空，commit 报错");
    check(gitletCheckoutHeadFile("a.txt") == 0, "checkout -- a.txt 恢复工作区文件");
    check(gitletRm("a.txt") == 0, "rm HEAD 快照中的 a.txt 记入 removed");
    check(capture(cmdStatus, NULL, out, sizeof(out), err, sizeof(err)) == 0 &&
              strstr(out, "=== Removed Files ===\na.txt\n\n") != NULL,
          "status 显示 Removed Files");
    check(capture(cmdRm, "a.txt", out, sizeof(out), err, sizeof(err)) != 0 &&
              strcmp(err, "No reason to remove the file.\n") == 0,
          "重复 rm 已标记删除的文件报错");
    putFile("a.txt", "AAA3");
    check(gitletAdd("a.txt") == 0, "add 撤销 removed 状态成功");
    check(capture(cmdStatus, NULL, out, sizeof(out), err, sizeof(err)) == 0 &&
              strstr(out, "=== Staged Files ===\na.txt\n\n") != NULL &&
              strstr(out, "=== Removed Files ===\n\n") != NULL,
          "add 后 removed 条目被摘掉");

    /* ---- 第二次 commit：快照继承 + 覆盖 ---- */
    check(gitletCommit("second commit") == 0, "第二次 commit 成功");
    check(getHeadCommit(head) == 0, "第二次 commit 后可读取 HEAD");
    strncpy(c2, head->hash, HASH_LEN);
    c2[HASH_LEN] = '\0';
    check(strcmp(head->parent_hash, c1) == 0 && head->file_count == 2,
          "第二次提交父哈希指向 c1 且继承 b.txt");
    {
        char h[HASH_LEN + 1], expect[HASH_LEN + 1];
        hashFile("a.txt", h);
        hashFile("a.txt", expect);
        check(strcmp(h, expect) == 0, "a.txt 内容哈希可复算");
        check(commitFindFile(head, "a.txt") >= 0 &&
                  strcmp(head->file_hashes[commitFindFile(head, "a.txt")], h) == 0,
              "第二次快照里的 a.txt 指向新内容 blob");
    }

    /* ---- log / global-log / find ---- */
    snprintf(found_line, sizeof(found_line), "Found %s\n", c2);
    check(capture(cmdFind, "second commit", out, sizeof(out), err, sizeof(err)) == 0 &&
              strcmp(out, found_line) == 0,
          "find 命中输出 Found <hash>");
    snprintf(found_line, sizeof(found_line), "Found %s\n", c1);
    check(capture(cmdFind, "first commit", out, sizeof(out), err, sizeof(err)) == 0 &&
              strcmp(out, found_line) == 0,
          "find 命中早期提交");
    check(capture(cmdLog, NULL, out, sizeof(out), err, sizeof(err)) == 0 &&
              strstr(out, "===\n") != NULL &&
              strstr(out, "Date: ") != NULL &&
              strstr(out, "second commit\n\n===") != NULL &&
              strstr(out, "first commit\n\n") != NULL &&
              strstr(out, c2) != NULL && strstr(out, c1) != NULL,
          "log 按父链输出且格式正确");
    check(strstr(out, c2) < strstr(out, c1), "log 中最新提交在前");
    check(capture(cmdGlobalLog, NULL, out, sizeof(out), err, sizeof(err)) == 0 &&
              strstr(out, c2) != NULL && strstr(out, c1) != NULL,
          "global-log 输出全部提交");
    check(!hasUncommittedChanges(), "第二次 commit 后工作区无未提交改动");

    /* ---- 第三次 commit：删除已追踪文件 ---- */
    check(gitletRm("b.txt") == 0, "rm HEAD 中的 b.txt 成功");
    check(gitletCommit("third commit") == 0, "第三次 commit 成功");
    check(getHeadCommit(head) == 0, "第三次 commit 后可读取 HEAD");
    strncpy(c3, head->hash, HASH_LEN);
    c3[HASH_LEN] = '\0';
    check(strcmp(head->parent_hash, c2) == 0 &&
              head->file_count == 1 && commitFindFile(head, "a.txt") >= 0 &&
              commitFindFile(head, "b.txt") < 0,
          "第三次快照删除了 b.txt 且保留 a.txt");
    check(!fileExists("b.txt") && !hasUncommittedChanges(),
          "rm 删除工作区文件，commit 后工作区干净");

    /* ---- 与组长分支线的衔接：branch / checkout / merge ---- */
    check(gitletBranch("aaa") == 0 && gitletBranch("dev") == 0, "创建 aaa/dev 分支");
    check(capture(cmdStatus, NULL, out, sizeof(out), err, sizeof(err)) == 0 &&
              strstr(out, "=== Branches ===\naaa\ndev\n*master\n\n") != NULL,
          "status 分支按字典序且当前分支带 *");
    check(gitletCheckoutBranch("dev") == 0, "checkout 到 dev 分支");
    putFile("c.txt", "CCC");
    check(gitletAdd("c.txt") == 0 && gitletCommit("dev commit") == 0,
          "dev 分支 add + commit 成功");
    check(getHeadCommit(head) == 0, "读取 dev 分支 HEAD");
    strncpy(c4, head->hash, HASH_LEN);
    c4[HASH_LEN] = '\0';
    check(gitletCheckoutBranch("master") == 0, "checkout 切回 master");
    check(!fileExists("c.txt"), "切回 master 后 c.txt 不在工作区");
    putFile("d.txt", "DDD");
    check(gitletAdd("d.txt") == 0 && gitletCommit("master commit") == 0,
          "master 分支 add + commit 成功");
    check(getHeadCommit(head) == 0, "读取 master 分支 HEAD");
    strncpy(c5, head->hash, HASH_LEN);
    c5[HASH_LEN] = '\0';

    check(gitletMerge("dev") == 0, "merge dev 成功（真合并）");
    check(getHeadCommit(head) == 0, "读取合并提交");
    strncpy(cm, head->hash, HASH_LEN);
    cm[HASH_LEN] = '\0';
    check(strcmp(head->parent_hash, c5) == 0 &&
              strcmp(head->merge_parent_hash, c4) == 0 &&
              head->file_count == 3,
          "合并提交双父正确且快照含 a/c/d 三个文件");
    snprintf(found_line, sizeof(found_line), "Merge: %s %s\n", c5, c4);
    check(capture(cmdLog, NULL, out, sizeof(out), err, sizeof(err)) == 0 &&
              strstr(out, found_line) != NULL,
          "log 对合并提交输出 Merge 行");
    check(capture(cmdGlobalLog, NULL, out, sizeof(out), err, sizeof(err)) == 0 &&
              strstr(out, c1) != NULL && strstr(out, c2) != NULL &&
              strstr(out, c3) != NULL && strstr(out, c4) != NULL &&
              strstr(out, c5) != NULL && strstr(out, cm) != NULL,
          "global-log 包含全部分支的全部 6 个提交");
    snprintf(found_line, sizeof(found_line), "Found %s\n", c4);
    check(capture(cmdFind, "dev commit", out, sizeof(out), err, sizeof(err)) == 0 &&
              strcmp(out, found_line) == 0,
          "find 能命中另一分支的提交");
    check(capture(cmdStatus, NULL, out, sizeof(out), err, sizeof(err)) == 0 &&
              strcmp(out, "=== Branches ===\naaa\ndev\n*master\n\n"
                          "=== Staged Files ===\n\n"
                          "=== Removed Files ===\n\n") == 0,
          "合并后 status 干净");
    check(!hasUncommittedChanges(), "合并后工作区无未提交改动");

    free(head);
    printf("\n==== 组员 B 提交线自测结束：%d 项失败 ====\n", failures);
    return failures == 0 ? 0 : 1;
}
